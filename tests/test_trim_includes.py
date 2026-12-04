"""kf layout trim-includes: Clang usage plus the token check decide a file's headers."""

from __future__ import annotations

import os
import shutil
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from scripts.kf.fragments import write_joined
from scripts.kf.manifest import Manifest, Profile, Unit
from scripts.kf.trim_includes import remove_lines, run, spelled_identifiers

UNITS_TOML = """\
[profiles.p]
language = "c"
compiler = "gcc272cdk-native"
optimization = "O2"
small_data = 0
aspsx_version = "2.79"
cc1_flags = []

[[unit]]
unit = "st.split"
image = "ST.EXE"
sources = ["src/game/one.c", "src/game/two.c"]
profile = "p"

[[unit]]
unit = "st.whole"
image = "ST.EXE"
source = "src/game/three.c"
profile = "p"
"""

JOINED = "build/gen/tu/st/split.c"

FILES = {
    "config/units.toml": UNITS_TOML,
    "include/alpha.h": "#ifndef ALPHA_H\n#define ALPHA_H\nint alpha(void);\n#endif\n",
    "include/beta.h": "#ifndef BETA_H\n#define BETA_H\n#define BETA 2\n#endif\n",
    "include/gamma.h": "#ifndef GAMMA_H\n#define GAMMA_H\ntypedef int gamma_t;\n#endif\n",
    "include/umbrella.h": "#ifndef UMBRELLA_H\n#define UMBRELLA_H\n#include <gamma.h>\n#endif\n",
    "include/call_local.h": "#ifndef CALL_LOCAL_H\n#define CALL_LOCAL_H\n"
                            "#define CALL() alpha()\n#endif\n",
    # The first source of a joined unit. Uses alpha() only through CALL();
    # BETA appears in a comment and a string.
    "src/game/one.c": "#include <alpha.h>\n#include <beta.h>\n#include <gamma.h>\n"
                      "#include <call_local.h>\n\n"
                      "/* BETA */\nint one(void) { const char *s = \"BETA\"; return CALL(); }\n",
    # The second: gamma_t reaches it through the umbrella it lists, which
    # one.c's gamma.h already brought, so every line is neutral here.
    "src/game/two.c": "#include <umbrella.h>\n#include <beta.h>\n\ngamma_t two;\n",
    # A unit of one file: its includes are the real ones.
    "src/game/three.c": "#include <alpha.h>\n#include <gamma.h>\n#include <beta.h>\n\n"
                        "gamma_t three;\n",
}


def manifest(root: Path) -> Manifest:
    write_joined(root, JOINED, ["src/game/one.c", "src/game/two.c"])
    profile = Profile("p", "c", "gcc272cdk-native", "O2", 0, "2.79", ())
    return Manifest({"p": profile}, (
        Unit("st.split", "ST.EXE", JOINED, "p", ()),
        Unit("st.whole", "ST.EXE", "src/game/three.c", "p", ()),
    ))


@unittest.skipIf(shutil.which("cpppsx-272cdk") is None, "needs the nix develop toolchain")
class TrimIncludesTests(unittest.TestCase):
    def setUp(self) -> None:
        self._directory = tempfile.TemporaryDirectory(prefix="kf-trim-test-")
        self.root = Path(self._directory.name)
        for relative, text in FILES.items():
            path = self.root / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
        (self.root / "sdk").mkdir()
        self.env = mock.patch.dict(os.environ, {"PSYQ_INCLUDE": str(self.root / "sdk")})
        self.env.start()

    def tearDown(self) -> None:
        self.env.stop()
        self._directory.cleanup()

    def text(self, relative: str) -> str:
        return (self.root / relative).read_text()

    def test_check_reports_and_writes_nothing(self) -> None:
        with mock.patch("builtins.print"):
            self.assertEqual(run(repo=self.root, check=True, jobs=1, manifest=manifest(self.root)), 1)
        self.assertEqual(self.text("src/game/one.c"), FILES["src/game/one.c"])

    def test_neutral_unused_lines_go(self) -> None:
        with mock.patch("builtins.print"):
            self.assertEqual(run(repo=self.root, jobs=1, manifest=manifest(self.root)), 0)
        # alpha.h stays for the macro body's alpha(); the macro-only beta.h
        # goes. gamma.h is unused in one.c but brings the typedef the unit
        # reads first here, so dropping it would move tokens: it stays.
        self.assertEqual(self.text("src/game/one.c").split("\n\n")[0],
                         "#include <alpha.h>\n#include <gamma.h>\n#include <call_local.h>")
        self.assertEqual(self.text("src/game/two.c").split("\n\n")[0], "#include <umbrella.h>")
        # In the one-file unit alpha.h brings a declaration and stays; the
        # macro-only beta.h adds no token and goes.
        self.assertEqual(self.text("src/game/three.c").split("\n\n")[0],
                         "#include <alpha.h>\n#include <gamma.h>")
        with mock.patch("builtins.print"):
            self.assertEqual(run(repo=self.root, check=True, jobs=1, manifest=manifest(self.root)), 0)

    def test_effective_drops_lines_that_bring_tokens(self) -> None:
        with mock.patch("builtins.print"):
            run(repo=self.root, jobs=1, effective=True, manifest=manifest(self.root),
                fragments=["src/game/three.c"])
        self.assertEqual(self.text("src/game/three.c").split("\n\n")[0], "#include <gamma.h>")
        self.assertEqual(self.text("src/game/one.c"), FILES["src/game/one.c"])


class HelperTests(unittest.TestCase):
    def test_spelled_identifiers_skip_comments_literals_and_includes(self) -> None:
        names = spelled_identifiers('#include <beta.h>\n/* BETA */ int x = \'B\'; '
                                    'char *s = "BETA"; // BETA\nint y = BETA;\n')
        self.assertEqual(names, {"int", "x", "char", "s", "y", "BETA"})
        self.assertNotIn("beta", names)

    def test_remove_lines(self) -> None:
        self.assertEqual(remove_lines("a\nb\nc\n", [2]), "a\nc\n")


if __name__ == "__main__":
    unittest.main()
