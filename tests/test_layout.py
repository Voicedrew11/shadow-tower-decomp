from __future__ import annotations

import re
import shutil
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from scripts.kf import layout
from scripts.kf.layout import (
    UnitSpec,
    normalize,
    snapshot,
    verify,
)

INCLUDE_RE = re.compile(r'^\s*#\s*include\s+([<"])([^>"]+)[>"]')
# address.h's claim macros expand to nothing.
CLAIM_MACRO_RE = re.compile(r"^\s*(ADDRESS|ADDRESS_AT|DATA|DATA_AT|RODATA|SDATA|JUMPTABLES)\(")


def fake_preprocess(root: Path, unit: UnitSpec) -> str:
    """A cpp stand-in: inlines quoted includes once per file, keeps markers.

    Repo headers in these fixtures are all guarded, so a header's second
    inclusion adds nothing, exactly like cpp with the guard. Comments and
    other directives vanish as in cpp output; macros stay unexpanded, which
    is enough to compare two layouts of the same text.
    """
    seen: set[Path] = set()

    def expand(path: Path) -> list[str]:
        out = [f'# 1 "{path.relative_to(root).as_posix()}"']
        text = re.sub(r"/\*.*?\*/", lambda match: "\n" * match.group().count("\n"),
                      path.read_text(), flags=re.S)
        for number, line in enumerate(text.splitlines(), 1):
            match = INCLUDE_RE.match(line)
            if match is None:
                out.append("" if line.lstrip().startswith("#") or CLAIM_MACRO_RE.match(line)
                           else line)
                continue
            target = (path.parent / match.group(2) if match.group(1) == '"'
                      else root / "include" / match.group(2)).resolve()
            if target.suffix == ".h" and target in seen:
                out.append("")
                continue
            seen.add(target)
            out.extend(expand(target))
            out.append(f'# {number + 1} "{path.relative_to(root).as_posix()}" 2')
        return out

    return "\n".join(expand(root / unit.source)) + "\n"


UNITS_TOML = """\
[profiles.p]
language = "c"
compiler = "gcc272cdk-native"
optimization = "O2"
small_data = 0
aspsx_version = "2.79"
cc1_flags = []

[[unit]]
unit = "st.math"
image = "ST.EXE"
source = "src/game/math/math.c"
profile = "p"

[[unit]]
unit = "st.player"
image = "ST.EXE"
sources = ["src/game/player/player_status.c", "src/game/player/player_damage.c"]
profile = "p"
"""

HEADER = """\
#ifndef ST_PLAYER_H
#define ST_PLAYER_H
/* player.h */
extern int viewer_hp;
#endif
"""

MATH = """\
/*
 * ST.EXE: math helpers.
 */
#include <kf/lib/address.h>
#include <st/player.h>

RODATA(0x80011000, 0x10)

ADDRESS(0x80020000, 0x10)
int math_twice(int x)
{
    return x * 2;
}
"""

STATUS = """\
/* ST.EXE: the player's status (first source of st.player). */
#include <kf/lib/address.h>
#include <st/player.h>

RODATA(0x80011100, 0x20)

ADDRESS(0x80040000, 0x20)
void player_kill(void)
{
    viewer_hp = 0;
}

ADDRESS(0x80040020, 0x20)
void player_heal(int amount)
{
    viewer_hp += amount;
}
"""

DAMAGE = """\
/* ST.EXE: the player's damage (st.player, after player_status.c). */
#include <kf/lib/address.h>
#include <st/player.h>

DATA(0x80080104, 0x4, ".sdata")
static int shake = 0;

ADDRESS(0x80040040, 0x20)
void player_damage(int amount)
{
    shake = amount;
    viewer_hp -= amount;
}
"""


class Fixture:
    def __init__(self) -> None:
        self._directory = tempfile.TemporaryDirectory(prefix="kf-layout-")
        self.root = Path(self._directory.name)
        files = {
            "config/units.toml": UNITS_TOML,
            "include/kf/lib/address.h": "#ifndef A_H\n#define A_H\n#define ADDRESS(va, size)\n"
                                        "#define ADDRESS_AT(i, va, size)\n#define DATA(va, s, sec)\n"
                                        "#define RODATA(va, s)\n#define SDATA(va, s)\n#endif\n",
            "include/st/player.h": HEADER,
            "src/game/math/math.c": MATH,
            "src/game/player/player_status.c": STATUS,
            "src/game/player/player_damage.c": DAMAGE,
        }
        for relative, text in files.items():
            path = self.root / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)

    def close(self) -> None:
        self._directory.cleanup()


class NormalizeTests(unittest.TestCase):
    def test_markers_and_whitespace_do_not_count(self) -> None:
        one = normalize('# 1 "src/a.c"\nint  x =\n  0x10 ;\n# 4 "src/a.c" 2\n')
        two = normalize('# 1 "src/units/a/../../a.c"\n\n\nint x=0x10;\n')
        self.assertEqual([t.text for t in one], [t.text for t in two])
        self.assertEqual([t.text for t in one], ["int", "x", "=", "0x10", ";"])

    def test_spellings_count(self) -> None:
        self.assertNotEqual([t.text for t in normalize("int x = 0x10;")],
                            [t.text for t in normalize("int x = 16;")])
        self.assertNotEqual([t.text for t in normalize('char *s = "a  b";')],
                            [t.text for t in normalize('char *s = "a b";')])
        self.assertEqual([t.text for t in normalize('s = "a // b"; c = \'"\';')],
                         ["s", "=", '"a // b"', ";", "c", "=", "'\"'", ";"])

    def test_pass_through_directives_stay_one_token(self) -> None:
        tokens = [t.text for t in normalize("#pragma   pack (4)\nint x;\n")]
        self.assertEqual(tokens, ["#pragma pack (4)", "int", "x", ";"])

    def test_origins_follow_markers(self) -> None:
        tokens = normalize('# 1 "src/a.c"\nint x;\n# 7 "src/units/st/../../b.c" 1\nlong y;\n',
                           origins=True)
        self.assertEqual((tokens[0].path, tokens[0].line), ("src/a.c", 1))
        self.assertEqual((tokens[3].path, tokens[3].line), ("src/b.c", 7))


class SnapshotVerifyTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fixture = Fixture()
        self.root = self.fixture.root
        patcher = mock.patch.object(layout, "preprocess", fake_preprocess)
        patcher.start()
        self.addCleanup(patcher.stop)
        self.addCleanup(self.fixture.close)
        env = mock.patch.dict("os.environ", {"PSYQ_INCLUDE": ""})
        env.start()
        self.addCleanup(env.stop)
        with mock.patch("builtins.print"):
            snapshot(self.root, jobs=1)

    def _verify(self) -> int:
        with mock.patch("builtins.print"):
            return verify(self.root, jobs=1)

    def test_joined_unit_compiles_its_listed_sources_in_order(self) -> None:
        units = {unit.name: unit for unit in layout.read_units(self.root)}
        unity = self.root / units["st.player"].source
        self.assertEqual(re.findall(r'#include "([^"]+)"', unity.read_text())[-2:],
                         ["../../../../src/game/player/player_status.c",
                          "../../../../src/game/player/player_damage.c"])
        self.assertEqual(units["st.math"].source, "src/game/math/math.c")

    def test_moving_code_between_listed_files_keeps_every_token(self) -> None:
        status = self.root / "src/game/player/player_status.c"
        damage = self.root / "src/game/player/player_damage.c"
        heal = STATUS[STATUS.index("ADDRESS(0x80040020"):]
        status.write_text(STATUS.replace(heal, ""))
        damage.write_text(DAMAGE.replace('#include <st/player.h>\n',
                                         '#include <st/player.h>\n\n' + heal))
        self.assertEqual(self._verify(), 0)

    def test_verify_reports_the_first_changed_token(self) -> None:
        path = self.root / "src/game/player/player_damage.c"
        path.write_text(path.read_text().replace("shake = amount;", "shake = amount + 1;"))
        with mock.patch("builtins.print") as printed:
            self.assertEqual(verify(self.root, jobs=1), 1)
        output = "\n".join(str(call.args[0]) for call in printed.call_args_list if call.args)
        self.assertIn("st.player: first difference", output)
        self.assertIn("src/game/player/player_damage.c:", output)

    def test_reordering_the_list_is_a_difference(self) -> None:
        toml = self.root / "config/units.toml"
        toml.write_text(UNITS_TOML.replace(
            '["src/game/player/player_status.c", "src/game/player/player_damage.c"]',
            '["src/game/player/player_damage.c", "src/game/player/player_status.c"]'))
        self.assertEqual(self._verify(), 1)


@unittest.skipUnless(shutil.which("cpppsx-272cdk"), "needs the flake's cpppsx-272cdk")
class RealPreprocessorTests(unittest.TestCase):
    def test_snapshot_verify_with_cpp(self) -> None:
        fixture = Fixture()
        try:
            with mock.patch.dict("os.environ", {"PSYQ_INCLUDE": ""}), mock.patch("builtins.print"):
                snapshot(fixture.root, jobs=2)
                self.assertEqual(verify(fixture.root, jobs=2), 0)
        finally:
            fixture.close()


if __name__ == "__main__":
    unittest.main()
