"""`kf try`: --function lookup and alternative sources beside fragments."""

from __future__ import annotations

import contextlib
import io
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

from scripts.kf import trial
from scripts.kf.delink import Function
from scripts.kf.paths import REPO

BINDINGS = """# GENERATED
image\tva\tkind\tname\tunit\tsource\tline\tordinal
ST.EXE\t0x80038438\tfunction\tvram_move_to\tst.effect_spawn\tsrc/game/gfx/vram.c\t5\t7
VS.EXE\t0x80033400\tfunction\tvram_move_to\tvs.effect_spawn_run\tsrc/game/gfx/vram.c\t6\t4
ST.EXE\t0x80036484\tfunction\teffect_spawn\tst.effect_spawn\tsrc/st/effect_spawn.c\t40\t0
ST.EXE\t0x80087ed8\tdata\teffect_spawn_data\tst.effect_spawn\tsrc/st/effect_spawn.c\t30\t0
"""


class FindFunctionTests(unittest.TestCase):
    def setUp(self) -> None:
        self.directory = tempfile.TemporaryDirectory(prefix="kf-try-")
        self.bindings = Path(self.directory.name) / "bindings.tsv"
        self.bindings.write_text(BINDINGS)

    def tearDown(self) -> None:
        self.directory.cleanup()

    def test_unique_function_names_its_unit_and_fragment(self) -> None:
        row = trial.find_function("effect_spawn", bindings=self.bindings)
        self.assertEqual((row["unit"], row["source"], row["line"]),
                         ("st.effect_spawn", "src/st/effect_spawn.c", "40"))

    def test_shared_function_needs_an_image(self) -> None:
        with self.assertRaisesRegex(ValueError, "several images.*pass --image"):
            trial.find_function("vram_move_to", bindings=self.bindings)
        self.assertEqual(trial.find_function("vram_move_to", "vs", self.bindings)["unit"],
                         "vs.effect_spawn_run")
        self.assertEqual(trial.find_function("vram_move_to", "ST.EXE", self.bindings)["unit"],
                         "st.effect_spawn")

    def test_data_and_unknown_names_are_not_functions(self) -> None:
        for name in ("effect_spawn_data", "missing"):
            with self.assertRaisesRegex(ValueError, "not a claimed function"):
                trial.find_function(name, bindings=self.bindings)

    def test_missing_bindings_asks_for_a_build(self) -> None:
        with self.assertRaisesRegex(ValueError, "run `kf build`"):
            trial.find_function("effect_spawn", bindings=self.bindings.with_name("none.tsv"))


class CompareTests(unittest.TestCase):
    def _run(self, *, source: Path | None, function: str | None, unit_name: str | None = None):
        functions = tuple(Function("ST.EXE", va, 16, 16, 1, name, "test", "test")
                          for va, name in ((0x80036484, "effect_spawn"),
                                           (0x80038438, "vram_move_to")))
        unit = SimpleNamespace(
            unit="st.effect_spawn", image="ST.EXE", image_key="st", functions=functions,
            profile="p", object_name="80036484_effect_spawn.o", defines=(),
            source_path=REPO / "src/units/st/effect_spawn.c")
        manifest = mock.Mock()
        manifest.by_name.return_value = {"st.effect_spawn": unit}
        manifest.profiles = {"p": SimpleNamespace(
            optimization="O2", small_data=0, aspsx_version="2.79", cc1_flags=(),
            compiler="gcc272cdk-native")}
        same = {"effect_spawn": ["nop"], "vram_move_to": ["nop"]}
        compiled = {"effect_spawn": ["nop"], "vram_move_to": ["jr ra"]}
        row = {"unit": "st.effect_spawn", "source": "src/game/gfx/vram.c", "line": "5"}
        output = io.StringIO()
        with mock.patch.object(trial, "load_manifest", return_value=manifest), \
                mock.patch.object(trial, "find_function", return_value=row) as find, \
                mock.patch.object(trial.compiler, "compile_source") as compile_source, \
                mock.patch.object(trial, "_load_object"), \
                mock.patch.object(trial, "listing", side_effect=[compiled, same]), \
                mock.patch.object(Path, "is_file", return_value=True), \
                contextlib.redirect_stdout(output):
            result = trial.compare(unit_name, source, 0, flow=False, function=function)
        return result, output.getvalue(), compile_source.call_args, find

    def test_function_selects_its_unit_and_reports_only_itself(self) -> None:
        result, text, call, find = self._run(source=None, function="vram_move_to")
        find.assert_called_once_with("vram_move_to", None)
        self.assertEqual(result, 1)
        self.assertIn("vram_move_to: unit st.effect_spawn, src/game/gfx/vram.c:5", text)
        self.assertIn("DIFF    vram_move_to", text)
        self.assertNotIn("effect_spawn (listing only)", text)
        self.assertIn("0/1 identical listings", text)
        self.assertEqual(call.args[0], REPO / "src/units/st/effect_spawn.c")
        self.assertNotIn(REPO / "src/units/st", call.args[7])

    def test_alternative_source_resolves_fragments_from_the_unit_directory(self) -> None:
        alternative = Path("/tmp/alt.c")
        result, text, call, _find = self._run(source=alternative, function=None,
                                              unit_name="st.effect_spawn")
        self.assertEqual(result, 1)
        self.assertIn("1/2 identical listings", text)
        self.assertEqual(call.args[0], alternative)
        self.assertEqual(call.args[7][0], REPO / "src/units/st")

    def test_unit_and_function_must_agree(self) -> None:
        with self.assertRaisesRegex(ValueError, "belongs to unit 'st.effect_spawn'"):
            self._run(source=None, function="vram_move_to", unit_name="st.other")


if __name__ == "__main__":
    unittest.main()
