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
    apply,
    definition_end,
    extract_range_claims,
    header_is_safe,
    normalize,
    parse_fragment,
    read_units_map,
    rewrite_paths,
    set_unit_source,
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
unit = "st.bss_pad"
image = "ST.EXE"
source = "src/st/bss_pad.c"
profile = "p"

[[unit]]
unit = "st.math"
image = "ST.EXE"
source = "src/st/math.c"
profile = "p"

[[unit]]
unit = "st.player"
image = "ST.EXE"
source = "src/st/player.c"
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
/* The angle table's literals. */
SDATA(0x80080000, 0x8)

ADDRESS(0x80020000, 0x10)
int math_twice(int x)
{
    return x * 2; /* } in a comment */
}

#include "../lib/shared.inc"
"""

SHARED = """\
/* Shared with VS.EXE. */
ADDRESS_AT("ST", 0x80020010, 0x8)
ADDRESS_AT("VS", 0x80030010, 0x8)
int shared_one(void)
{
    return 1;
}
"""

PLACEMENT = """\
/* ST.EXE placement: pad buffers. */
#include <kf/lib/address.h>
DATA(0x80090000, 0x10, ".bss")
int pad_buffers[4];
"""

PLAYER = """\
/*
 * ST.EXE: the player (one object).
 */
#include <kf/lib/address.h>
#include <st/player.h>

RODATA(0x80011100, 0x20)

/* Object head: a word nothing references. */
DATA(0x80080100, 0x4, ".sdata")
static int head_word = 0;

#define SCALE(x) ((x) * 3)

#define FIRST_ONLY 7

/* Kills the player. */
ADDRESS(0x80040000, 0x20)
void player_kill(void)
{
    viewer_hp = SCALE(FIRST_ONLY);
}

ADDRESS(0x80040020, 0x20)
void player_heal(int amount)
{
    char *text = "{ not a brace";

    viewer_hp += amount + text[0];
}
#undef FIRST_ONLY

/* Damage state. */
DATA(0x80080104, 0x4, ".sdata")
static int shake = 0;

ADDRESS(0x80040040, 0x20)
void player_damage(int amount)
{
    shake = amount;
    viewer_hp -= SCALE(amount);
}

#include "../lib/shared.inc"

#define LATE 2

ADDRESS(0x80040080, 0x20)
void player_update(void)
{
    viewer_hp += LATE;
}

/* Object tail. */
DATA(0x80080108, 0x4, ".sdata")
static int tail_word = 0;
"""

UNITS_MAP = """\
# GENERATED test map
# action: moved / split:N / placement
unit\timage\told_source\tnew_wrapper\taction\tfragments\tfirst_function\tlast_function\tfunctions\tdata_claims\tdata_notes\tshared_fragments_included\tnew_location_or_fragments
st.bss_pad\tST.EXE\tsrc/st/bss_pad.c\tsrc/units/st/bss_pad.c\tplacement\t1\t-\t-\t0\t1\tpad_buffers\t-\tstays whole as its own wrapper
st.math\tST.EXE\tsrc/st/math.c\tsrc/units/st/math.c\tmoved\t1\tmath_twice@0x80020000\tshared_one@0x80020010\t2\t0\t-\tsrc/game/math/shared.c\tsrc/game/math/math.c
st.player\tST.EXE\tsrc/st/player.c\tsrc/units/st/player.c\tsplit:4\t4\tplayer_kill@0x80040000\tplayer_update@0x80040080\t5\t3\twrapper keeps head_word tail_word\tsrc/game/math/shared.c\t\
1. src/game/player/player_status.c [player_kill@0x80040000 .. player_heal@0x80040020; 2 fn; defines FIRST_ONLY] | \
2. src/game/player/player_damage.c [player_damage@0x80040040 .. player_damage@0x80040040; 1 fn; data shake] | \
3. src/game/math/shared.c [shared_one@0x80020010 .. shared_one@0x80020010; 1 fn; existing shared fragment] | \
4. src/game/player/player_update.c [player_update@0x80040080 .. player_update@0x80040080; 1 fn; defines LATE]
# shared src/lib fragments (multi-image, ADDRESS_AT / bind-by-name), moved as-is:
# src/lib/shared.inc\t-> src/game/math/shared.c
# src/lib/orphan.c\t-> delete (orphan: no unit lists or includes it)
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
            "src/st/math.c": MATH,
            "src/st/player.c": PLAYER,
            "src/st/bss_pad.c": PLACEMENT,
            "src/lib/shared.inc": SHARED,
            "src/lib/orphan.c": "/* stale */\n",
            "layout/units_map.tsv": UNITS_MAP,
            "config/retail/function_identities.tsv":
                "# MANUALLY MANAGED\nimage\tva\tname\tevidence\tnote\n"
                "ST.EXE\t0x80040040\tplayer_damage\tasm;src/st/player.c st.player\tdamage\n"
                "ST.EXE\t0x80020000\tmath_twice\tasm;src/st/math.c st.math\tdoubles\n",
            "docs/notes.md": "See `src/st/player.c` and `src/lib/shared.inc`;\n"
                             "`st/math.c` doubles.\nplayer_update lives in src/st/player.c.\n",
        }
        for relative, text in files.items():
            path = self.root / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)

    def tree(self) -> dict[str, str]:
        return {path.relative_to(self.root).as_posix(): path.read_text()
                for path in sorted(self.root.rglob("*")) if path.is_file()
                and path.relative_to(self.root).parts[0] != "build"}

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


class ScannerTests(unittest.TestCase):
    def test_definition_end_skips_literals_and_comments(self) -> None:
        lines = PLAYER.splitlines()
        start = lines.index("void player_heal(int amount)")
        self.assertEqual(lines[definition_end(lines, start, True)], "}")
        data = ["static int t[2] = {", "    1, /* ; */ 2", "};", "int after;"]
        self.assertEqual(definition_end(data, 0, False), 2)

    def test_range_claims_leave_with_their_comment(self) -> None:
        remaining, claims = extract_range_claims(MATH.splitlines())
        self.assertEqual(claims, ["RODATA(0x80011000, 0x10)", "/* The angle table's literals. */",
                                  "SDATA(0x80080000, 0x8)"])
        self.assertTrue(remaining[0].startswith("/*"))
        self.assertNotIn("SDATA(0x80080000, 0x8)", remaining)
        # The blank lines around the claims collapse to one.
        self.assertEqual(remaining[4:7], ["#include <st/player.h>", "",
                                          "ADDRESS(0x80020000, 0x10)"])

    def test_parse_fragment(self) -> None:
        fragment = parse_fragment("3. src/game/x.c [a@0x1 .. b@0x2; 2 fn; data d1,d2; "
                                  "defines M; nests y.c; existing shared fragment]")
        self.assertEqual((fragment.path, fragment.first, fragment.last), ("src/game/x.c", "a", "b"))
        self.assertEqual((fragment.data, fragment.defines, fragment.shared),
                         (("d1", "d2"), ("M",), True))

    def test_set_unit_source(self) -> None:
        text = set_unit_source(UNITS_TOML, "st.math", "src/units/st/math.c")
        self.assertIn('source = "src/units/st/math.c"', text)
        self.assertIn('source = "src/st/player.c"', text)
        with self.assertRaises(ValueError):
            set_unit_source(UNITS_TOML, "st.nope", "x")

    def test_thin_wrapper_head_stays_within_100_columns(self) -> None:
        def row(unit: str, target: str) -> layout.MapRow:
            return layout.MapRow(unit, "FDAT_012.BIN", "src/fdat/x.c",
                                 f"src/units/fdat_012/{unit.split('.')[1]}.c", "moved",
                                 target=target)

        short = layout.thin_wrapper(row("fdat_012.map_a", "src/maps/012_a/a.c"), [])
        self.assertEqual(short[0], "/* FDAT_012.BIN object fdat_012.map_a (WIP module boundary): "
                                   "maps/012_a/a.c. */")
        long = layout.thin_wrapper(
            row("fdat_012.map_start_creature_fall",
                "src/maps/012_cursed_region/start_creature_fall.c"), [])
        self.assertEqual(long[:3], [
            "/* FDAT_012.BIN object fdat_012.map_start_creature_fall (WIP module boundary):",
            " * maps/012_cursed_region/start_creature_fall.c. */",
            "#include <kf/lib/address.h>"])
        self.assertTrue(all(len(line) <= 100 for line in long))

    def test_header_safety(self) -> None:
        fixture = Fixture()
        try:
            root = fixture.root
            (root / "include/macros.h").write_text("/* only macros */\n#define X 1\n")
            (root / "include/open.h").write_text("int unguarded;\n")
            (root / "include/early.h").write_text(
                "#ifndef E\n#define E\n#endif\nint after_guard;\n")
            with mock.patch.dict("os.environ", {"PSYQ_INCLUDE": ""}):
                self.assertTrue(header_is_safe("st/player.h", "<", root, root))
                self.assertTrue(header_is_safe("macros.h", "<", root, root))
                self.assertFalse(header_is_safe("open.h", "<", root, root))
                self.assertFalse(header_is_safe("early.h", "<", root, root))
                self.assertFalse(header_is_safe("missing.h", "<", root, root))
        finally:
            fixture.close()


class ApplyTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fixture = Fixture()
        self.root = self.fixture.root
        self.map = self.root / "layout/units_map.tsv"
        patcher = mock.patch.object(layout, "preprocess", fake_preprocess)
        patcher.start()
        self.addCleanup(patcher.stop)
        self.addCleanup(self.fixture.close)
        env = mock.patch.dict("os.environ", {"PSYQ_INCLUDE": ""})
        env.start()
        self.addCleanup(env.stop)

    def _apply(self, **options) -> None:
        with mock.patch("builtins.print"):
            self.assertEqual(apply(self.map, self.root, use_git=False, **options), 0)

    def _verify(self) -> int:
        with mock.patch("builtins.print"):
            return verify(self.root, jobs=1)

    def test_map_parses(self) -> None:
        units_map = read_units_map(self.map)
        self.assertEqual([row.action for row in units_map.rows], ["placement", "moved", "split"])
        self.assertEqual(units_map.shared, {"src/lib/shared.inc": "src/game/math/shared.c"})
        self.assertEqual(units_map.orphans, ["src/lib/orphan.c"])
        self.assertTrue(units_map.rows[2].fragments[2].shared)

    def test_apply_keeps_every_token_and_is_idempotent(self) -> None:
        with mock.patch("builtins.print"):
            snapshot(self.root, jobs=1)
        self._apply()
        self.assertEqual(self._verify(), 0)
        tree = self.fixture.tree()
        self._apply()
        self.assertEqual(self.fixture.tree(), tree)

        self.assertNotIn("src/st/player.c", tree)
        self.assertNotIn("src/lib/orphan.c", tree)
        self.assertIn('source = "src/units/st/player.c"', tree["config/units.toml"])
        self.assertIn('source = "src/units/st/bss_pad.c"', tree["config/units.toml"])
        self.assertEqual(tree["src/units/st/bss_pad.c"], PLACEMENT)

        # Moved whole: the range claims (and their comment) go to the wrapper.
        wrapper = tree["src/units/st/math.c"]
        self.assertIn("RODATA(0x80011000, 0x10)\n/* The angle table's literals. */\n", wrapper)
        self.assertTrue(wrapper.rstrip().endswith('#include "../../game/math/math.c"'))
        math = tree["src/game/math/math.c"]
        self.assertNotIn("RODATA", math)
        self.assertIn('#include "shared.c"', math)

        # Split: head, shared include and tail stay in the wrapper, in order.
        player = tree["src/units/st/player.c"]
        includes = re.findall(r'#include "([^"]+)"', player)
        self.assertEqual(includes, ["../../game/player/player_status.c",
                                    "../../game/player/player_damage.c",
                                    "../../game/math/shared.c",
                                    "../../game/player/player_update.c"])
        self.assertIn("static int head_word", player)
        self.assertIn("#define SCALE", player)
        self.assertIn("static int tail_word", player)
        self.assertNotIn("FIRST_ONLY", player)
        status = tree["src/game/player/player_status.c"]
        self.assertTrue(status.startswith("/*\n * Part of ST.EXE object st.player"))
        self.assertIn("#include <st/player.h>\n", status)
        self.assertIn("#define FIRST_ONLY 7", status)
        self.assertTrue(status.rstrip().endswith("#undef FIRST_ONLY"))
        damage = tree["src/game/player/player_damage.c"]
        self.assertIn("static int shake", damage)
        self.assertNotIn("player_update", damage)
        self.assertIn("#define LATE 2", tree["src/game/player/player_update.c"])

    def test_verify_reports_the_first_changed_token(self) -> None:
        with mock.patch("builtins.print"):
            snapshot(self.root, jobs=1)
        self._apply()
        path = self.root / "src/game/player/player_damage.c"
        path.write_text(path.read_text().replace("shake = amount;", "shake = amount + 1;"))
        with mock.patch("builtins.print") as printed:
            self.assertEqual(verify(self.root, jobs=1), 1)
        output = "\n".join(str(call.args[0]) for call in printed.call_args_list if call.args)
        self.assertIn("st.player: first difference", output)
        self.assertIn("src/game/player/player_damage.c:", output)

    def test_subset_and_phases(self) -> None:
        self._apply(units=["st.math"], phase="move")
        self.assertTrue((self.root / "src/game/math/math.c").is_file())
        self.assertFalse((self.root / "src/units/st/math.c").exists())
        self.assertIn('source = "src/st/math.c"', (self.root / "config/units.toml").read_text())
        self._apply(units=["st.math"], phase="wrap")
        self.assertTrue((self.root / "src/units/st/math.c").is_file())
        self.assertIn('#include "shared.c"', (self.root / "src/game/math/math.c").read_text())
        # The untouched split unit's include of the moved shared fragment is respelled.
        self.assertIn('#include "../game/math/shared.c"',
                      (self.root / "src/st/player.c").read_text())
        self.assertIn('source = "src/st/player.c"', (self.root / "config/units.toml").read_text())

    def test_dry_run_changes_nothing(self) -> None:
        tree = self.fixture.tree()
        self._apply(dry_run=True)
        self.assertEqual(self.fixture.tree(), tree)

    def test_rewrite_paths(self) -> None:
        self._apply()
        with mock.patch("builtins.print"):
            self.assertEqual(rewrite_paths(self.map, self.root, check=True), 1)
            self.assertEqual(rewrite_paths(self.map, self.root), 0)
            self.assertEqual(rewrite_paths(self.map, self.root, check=True), 0)
        tsv = (self.root / "config/retail/function_identities.tsv").read_text()
        self.assertIn("asm;src/game/player/player_damage.c st.player", tsv)
        self.assertIn("asm;src/game/math/math.c st.math", tsv)
        notes = (self.root / "docs/notes.md").read_text()
        self.assertIn("`src/game/math/shared.c`", notes)
        self.assertIn("`game/math/math.c`", notes)
        self.assertIn("player_update lives in src/game/player/player_update.c", notes)
        # No name on the citation: the object (wrapper) stands in for the split unit.
        self.assertIn("See `src/units/st/player.c`", notes)
        # Include lines are apply's business, never rewritten here.
        self.assertIn('#include "shared.c"', (self.root / "src/game/math/math.c").read_text())
        # The headers have not moved in this tree: their include lines stay.
        self.assertIn("#include <st/player.h>\n", (self.root / "src/game/math/math.c").read_text())

    def test_rewrite_paths_respells_moved_headers(self) -> None:
        self._apply()
        (self.root / "include/game/player").mkdir(parents=True)
        (self.root / "include/st/player.h").rename(self.root / "include/game/player/player.h")
        notes = self.root / "docs/notes.md"
        notes.write_text(notes.read_text() + "viewer_hp is in st/player.h (include/st/player.h);"
                         " st/pad.h has not moved.\n")
        with mock.patch("builtins.print") as printed:
            self.assertEqual(rewrite_paths(self.map, self.root), 0)
            self.assertEqual(rewrite_paths(self.map, self.root, check=True), 0)
        for source in ("src/game/math/math.c", "src/units/st/player.c"):
            self.assertIn("#include <game/player/player.h>\n", (self.root / source).read_text())
        text = notes.read_text()
        self.assertIn("in game/player/player.h (include/game/player/player.h);", text)
        self.assertIn("st/pad.h has not moved", text)
        self.assertIn("include/st/pad.h", " ".join(str(call) for call in printed.call_args_list))
        self.assertEqual(layout.HEADERS["st/idgrid.h"], "game/menu/arrange_list.h")
        self.assertEqual(layout.HEADERS["optxt/state.h"], "frontend/opening/state.h")
        self.assertEqual(len(layout.HEADERS), 60)


@unittest.skipUnless(shutil.which("cpppsx-272cdk"), "needs the flake's cpppsx-272cdk")
class RealPreprocessorTests(unittest.TestCase):
    def test_snapshot_verify_with_cpp(self) -> None:
        fixture = Fixture()
        try:
            with mock.patch.dict("os.environ", {"PSYQ_INCLUDE": ""}), mock.patch("builtins.print"):
                snapshot(fixture.root, jobs=2)
                self.assertEqual(apply(fixture.root / "layout/units_map.tsv", fixture.root,
                                       use_git=False), 0)
                self.assertEqual(verify(fixture.root, jobs=2), 0)
        finally:
            fixture.close()


if __name__ == "__main__":
    unittest.main()

