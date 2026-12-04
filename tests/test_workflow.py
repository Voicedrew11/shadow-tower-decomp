from __future__ import annotations

import contextlib
import io
import json
import os
import shutil
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from scripts.kf import graph, progress
from scripts.kf.cli import _bank_functions, main as cli_main
from scripts.kf.delink import Function
from scripts.kf.graph import _build_line, _script_inputs, _write_generator
from scripts.kf.manifest import Unit, load as load_manifest
from scripts.kf.objdiff import generate_report
from scripts.kf.progress import (
    Current,
    Target,
    _bank_rows,
    _eligible_rows,
    _report_scores,
    _summary,
    classifications,
)
from scripts.kf.readme import END, START, render_block, write_block

from kf2_images import kf2_images
from scripts.kf.retail import IMAGE_LAYOUTS

from types import SimpleNamespace

# A manifest whose only unit belongs to GAME.EXE: the closure/relink gates apply.
STARTED_GAME = SimpleNamespace(units=(SimpleNamespace(image="GAME.EXE"),))


def sample_current(percent: float | None) -> Current:
    function = Function(
        "GAME.EXE", 0x80010000, 16, 16, 1, "sample", "test", "test"
    )
    unit = Unit(
        "game_sample",
        "GAME.EXE",
        "src/game/sample.c",
        "probe-gcc272cdk-o2-g0",
        (function,),
    )
    return Current(
        Target("GAME.EXE", function.va, function.symbol, function.body_size),
        unit,
        "a" * 64,
        percent,
        True,
        percent is not None,
    )

class ManifestTests(unittest.TestCase):
    def test_shared_body_is_a_transitive_build_and_progress_dependency(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'src/game').mkdir(parents=True)
            (root / 'src/lib').mkdir()
            (root / 'src/game/sample.c').write_text('#include "../lib/body.inc"\n')
            body = root / 'src/lib/body.inc'
            body.write_text('int sample(void) { return 1; }\n')
            manifest = load_manifest()
            with mock.patch.object(graph, 'REPO', root), \
                    mock.patch.object(progress, 'REPO', root), \
                    mock.patch.object(progress, 'toolchain_identity', return_value='test'):
                self.assertEqual(graph.IncludeScanner().headers('src/game/sample.c'),
                                 ['src/lib/body.inc'])
                before = progress.input_hash(sample_current(100).unit, manifest)
                body.write_text('int sample(void) { return 2; }\n')
                self.assertNotEqual(before, progress.input_hash(sample_current(100).unit, manifest))

    def test_c_fragment_is_a_transitive_build_and_progress_dependency(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'src/units/game').mkdir(parents=True)
            (root / 'src/game/core').mkdir(parents=True)
            (root / 'src/game/sample.c').write_text('#include "core/main.c"\n')
            (root / 'src/units/game/sample.c').write_text('#include "../../game/sample.c"\n')
            body = root / 'src/game/core/main.c'
            body.write_text('int sample(void) { return 1; }\n')
            unit = Unit("game.sample", "GAME.EXE", "src/units/game/sample.c",
                        "probe-gcc272cdk-o2-g0", sample_current(100).unit.functions)
            manifest = load_manifest()
            with mock.patch.object(graph, 'REPO', root), \
                    mock.patch.object(progress, 'REPO', root), \
                    mock.patch.object(progress, 'toolchain_identity', return_value='test'):
                self.assertEqual(graph.IncludeScanner().headers(unit.source),
                                 ['src/game/core/main.c', 'src/game/sample.c'])
                # The delink edge reads claims in fragments as well as unit sources.
                self.assertEqual(graph._fragment_inputs([unit]),
                                 ['src/game/core/main.c', 'src/game/sample.c'])
                before = progress.input_hash(unit, manifest)
                body.write_text('int sample(void) { return 2; }\n')
                self.assertNotEqual(before, progress.input_hash(unit, manifest))

    def test_delink_edge_depends_on_listed_sources(self) -> None:
        manifest = load_manifest()
        units = [unit for unit in manifest.units if unit.unit == "vs.anim_set"]
        self.assertTrue(units)
        self.assertIn("src/game/anim/anim_list.c", graph._fragment_inputs(units))

    def test_repository_manifest_has_valid_reconstruction_units(self) -> None:
        manifest = load_manifest()
        self.assertIn("probe-gcc272cdk-o2-g0", manifest.profiles)
        default = manifest.profiles["probe-gcc272cdk-o2-g0"]
        self.assertEqual((default.compiler, default.optimization, default.small_data,
                          default.aspsx_version), ("gcc272cdk-native", "O2", 0, "2.79"))
        self.assertEqual(
            len({unit.unit for unit in manifest.units}),
            len(manifest.units),
        )
        self.assertTrue(all(unit.source_path.is_file() for unit in manifest.units))
        self.assertTrue(all(
            function.scope == unit.scope
            for unit in manifest.units for function in unit.functions
        ))
        vendor_units = {
            unit.unit: unit
            for unit in manifest.units
            if unit.scope == "vendored"
        }
        self.assertTrue(all(
            function.scope == "vendored"
            for unit in vendor_units.values()
            for function in unit.functions
        ))
        # Units follow the linked order inside each image, and every unit is a
        # contiguous run of ascending claims. Data-only units linked first
        # (link = "first") lead their image's block and ascend among themselves.
        for image in {unit.image for unit in manifest.units}:
            units = [unit for unit in manifest.units if unit.image == image]
            first = [unit for unit in units if unit.linked_first]
            self.assertEqual(units[:len(first)], first)
            self.assertTrue(all(not unit.functions for unit in first))
            last = [unit for unit in units if unit.linked_last]
            self.assertTrue(all(not unit.functions for unit in last))
            rest = [unit for unit in units[len(first):] if not unit.linked_last]
            for group in (first, rest):
                starts = [unit.va for unit in group]
                self.assertEqual(starts, sorted(starts))
        for unit in manifest.units:
            for previous, following in zip(unit.functions, unit.functions[1:]):
                self.assertEqual(previous.va + previous.size, following.va)


class ProgressTests(unittest.TestCase):
    def test_vendored_verification_rows_do_not_enter_progress(self) -> None:
        row = sample_current(100.0)
        vendored = Current(
            row.target,
            Unit(
                row.unit.unit,
                row.unit.image,
                row.unit.source,
                row.unit.profile,
                row.unit.functions,
                scope="vendored",
            ),
            row.input_sha256,
            row.pct,
            row.compiled,
            row.scored,
        )
        self.assertEqual(_eligible_rows([row, vendored]), [row])

    def test_exact_is_strict_unless_loose_is_requested(self) -> None:
        row = sample_current(99.997)
        universe = {(row.target.image, row.target.va): row.target}
        strict = _summary(("GAME.EXE",), universe, [row], loose=False)
        loose = _summary(("GAME.EXE",), universe, [row], loose=True)
        self.assertEqual(strict["GAME.EXE"]["exact_functions"], 0)
        self.assertEqual(loose["GAME.EXE"]["exact_functions"], 1)

    def test_default_check_always_gates_data(self) -> None:
        with (
            mock.patch.object(progress, "current_state", return_value=(STARTED_GAME, {}, [], [])),
            mock.patch.object(progress, "load_baseline", return_value={}),
            mock.patch.object(progress, "print_status", return_value=0),
            mock.patch.object(progress, "_report_cleanliness"),
            mock.patch("scripts.kf.data_match.run", return_value=1) as data_gate,
            mock.patch("scripts.kf.data_reachability.run", return_value=0),
            mock.patch("scripts.kf.roundtrip.run", return_value=0),
            mock.patch("scripts.kf.readme.refresh", return_value=False),
            mock.patch("builtins.print"),
        ):
            self.assertEqual(progress.check(("GAME.EXE",)), 1)
        data_gate.assert_called_once()

    def test_check_does_not_gate_closure_or_relink_of_an_unstarted_image(self) -> None:
        unstarted = SimpleNamespace(units=())
        with (
            mock.patch.object(progress, "current_state", return_value=(unstarted, {}, [], [])),
            mock.patch.object(progress, "load_baseline", return_value={}),
            mock.patch.object(progress, "print_status", return_value=0),
            mock.patch.object(progress, "_report_cleanliness"),
            mock.patch("scripts.kf.data_match.run", return_value=0),
            mock.patch("scripts.kf.data_reachability.run", return_value=1) as reachability,
            mock.patch("scripts.kf.roundtrip.run", return_value=1) as roundtrip,
            mock.patch("scripts.kf.readme.refresh", return_value=False),
            mock.patch("builtins.print"),
        ):
            self.assertEqual(progress.check(("GAME.EXE",)), 0)
        reachability.assert_not_called()
        roundtrip.assert_not_called()

    def test_default_check_rejects_unowned_data_even_when_objects_match(self) -> None:
        with (
            mock.patch.object(progress, "current_state", return_value=(STARTED_GAME, {}, [], [])),
            mock.patch.object(progress, "load_baseline", return_value={}),
            mock.patch.object(progress, "print_status", return_value=0),
            mock.patch.object(progress, "_report_cleanliness"),
            mock.patch("scripts.kf.data_match.run", return_value=0),
            mock.patch("scripts.kf.data_reachability.run", return_value=1) as reachability,
            mock.patch("scripts.kf.roundtrip.run", return_value=0),
            mock.patch("scripts.kf.readme.refresh", return_value=False),
            mock.patch("builtins.print"),
        ):
            self.assertEqual(progress.check(("GAME.EXE",)), 1)
        reachability.assert_called_once_with(("GAME.EXE",))

    def test_default_check_rejects_unfaithful_target_even_when_objects_match(self) -> None:
        with (
            mock.patch.object(progress, "current_state", return_value=(STARTED_GAME, {}, [], [])),
            mock.patch.object(progress, "load_baseline", return_value={}),
            mock.patch.object(progress, "print_status", return_value=0),
            mock.patch.object(progress, "_report_cleanliness"),
            mock.patch("scripts.kf.data_match.run", return_value=0),
            mock.patch("scripts.kf.data_reachability.run", return_value=0),
            mock.patch("scripts.kf.roundtrip.run", return_value=1) as roundtrip,
            mock.patch("scripts.kf.readme.refresh", return_value=False),
            mock.patch("builtins.print"),
        ):
            self.assertEqual(progress.check(("GAME.EXE",)), 1)
        roundtrip.assert_called_once_with(("GAME.EXE",))

    def test_missing_objdiff_fuzzy_field_means_zero(self) -> None:
        scores, failures = _report_scores({
            "units": [{
                "name": "game_sample",
                "measures": {"total_code": "16", "total_functions": 1},
                "functions": [{"name": "sample", "size": "16"}],
            }]
        })
        self.assertEqual(scores, {"game_sample": 0.0})
        self.assertEqual(failures, [])

    def test_explicit_zero_fuzzy_does_not_fall_through_to_other_metric(self) -> None:
        scores, failures = _report_scores({
            "units": [{
                "name": "game_sample",
                "measures": {"total_code": "16", "total_functions": 1},
                "functions": [{
                    "name": "sample", "size": "16",
                    "fuzzy_match_percent": 0.0, "match_percent": 100.0,
                }],
            }]
        })
        self.assertEqual(scores, {"game_sample": 0.0})
        self.assertEqual(failures, [])

    def test_zero_total_report_unit_is_rejected(self) -> None:
        scores, failures = _report_scores({
            "units": [{"name": "dummy", "measures": {}}]
        })
        self.assertEqual(scores, {})
        self.assertEqual(len(failures), 1)

    def test_changed_input_is_distinct_from_unchanged_regression(self) -> None:
        row = sample_current(80.0)
        baseline = {
            (row.target.image, row.target.va): {
                "image": row.target.image,
                "va": hex(row.target.va),
                "unit": row.unit.unit,
                "name": row.target.name,
                "input_sha256": "b" * 64,
                "best_pct": "90.0",
                "hist_pct": "95.0",
                "banked_pct": "90.0",
                "code_size": "16",
            }
        }
        buckets = classifications([row], baseline)
        self.assertEqual(len(buckets["CHANGED"]), 1)
        self.assertEqual(buckets["REGRESS"], [])

    @staticmethod
    def _banked_exact(row: Current, input_sha256: str) -> dict[tuple[str, int], dict[str, str]]:
        return {
            (row.target.image, row.target.va): {
                "image": row.target.image,
                "va": hex(row.target.va),
                "unit": row.unit.unit,
                "name": row.target.name,
                "input_sha256": input_sha256,
                "best_pct": "100.000000000",
                "hist_pct": "100.000000000",
                "banked_pct": "100.000000000",
                "code_size": "16",
            }
        }

    def test_changed_input_banked_exact_row_below_exact_regresses(self) -> None:
        row = sample_current(99.5)
        buckets = classifications([row], self._banked_exact(row, "b" * 64))
        self.assertEqual(buckets["REGRESS"], [(row, buckets["REGRESS"][0][1])])
        self.assertEqual(buckets["CHANGED"], [])

    def test_changed_input_banked_exact_row_still_exact_is_only_changed(self) -> None:
        row = sample_current(100.0)
        buckets = classifications([row], self._banked_exact(row, "b" * 64))
        self.assertEqual(len(buckets["CHANGED"]), 1)
        self.assertEqual(buckets["REGRESS"], [])

    def _check_with(self, row: Current, baseline: dict) -> int:
        universe = {(row.target.image, row.target.va): row.target}
        with (
            mock.patch.object(progress, "current_state",
                              return_value=(STARTED_GAME, universe, [row], [])),
            mock.patch.object(progress, "load_baseline", return_value=baseline),
            mock.patch.object(progress, "print_status", return_value=0),
            mock.patch.object(progress, "_report_cleanliness"),
            mock.patch("scripts.kf.data_match.run", return_value=0),
            mock.patch("scripts.kf.data_reachability.run", return_value=0),
            mock.patch("scripts.kf.roundtrip.run", return_value=0),
            mock.patch("scripts.kf.readme.refresh", return_value=False),
            mock.patch("builtins.print"),
        ):
            return progress.check(("GAME.EXE",))

    def test_check_fails_when_changed_input_breaks_a_banked_exact_function(self) -> None:
        row = sample_current(99.5)
        self.assertEqual(self._check_with(row, self._banked_exact(row, "b" * 64)), 1)

    def test_check_passes_when_changed_input_keeps_a_banked_function_exact(self) -> None:
        row = sample_current(100.0)
        self.assertEqual(self._check_with(row, self._banked_exact(row, "b" * 64)), 0)

    @kf2_images
    def test_selective_bank_preserves_unrelated_rows(self) -> None:
        row = sample_current(100.0)
        unrelated = {
            "image": "OPEN.EXE",
            "va": "0x80020000",
            "unit": "open.unrelated",
            "name": "unrelated",
            "input_sha256": "b" * 64,
            "best_pct": "80.000000000",
            "hist_pct": "90.000000000",
            "banked_pct": "80.000000000",
            "code_size": "16",
        }
        old = {(unrelated["image"], int(unrelated["va"], 16)): unrelated}
        output = _bank_rows([row], old, (row.unit.unit,))
        by_identity = {
            (item["image"], int(str(item["va"]), 16)): item for item in output
        }
        self.assertEqual(by_identity[("OPEN.EXE", 0x80020000)], unrelated)
        banked = by_identity[(row.target.image, row.target.va)]
        self.assertEqual(banked["banked_pct"], "100.000000000")

    def test_selective_bank_rejects_nonexact_function(self) -> None:
        row = sample_current(99.999)
        with self.assertRaisesRegex(ValueError, "not exact"):
            _bank_rows([row], {}, (row.unit.unit,))

    @kf2_images
    def test_selective_function_bank_preserves_unrelated_rows(self) -> None:
        row = sample_current(100.0)
        unrelated = {
            "image": "OPEN.EXE",
            "va": "0x80020000",
            "unit": "open.unrelated",
            "name": "unrelated",
            "input_sha256": "b" * 64,
            "best_pct": "80.000000000",
            "hist_pct": "90.000000000",
            "banked_pct": "80.000000000",
            "code_size": "16",
        }
        old = {(unrelated["image"], int(unrelated["va"], 16)): unrelated}
        identity = row.target.image, row.target.va
        output = _bank_rows([row], old, selected_functions=(identity,))
        by_identity = {
            (item["image"], int(str(item["va"]), 16)): item for item in output
        }
        self.assertEqual(by_identity[("OPEN.EXE", 0x80020000)], unrelated)
        self.assertEqual(by_identity[identity]["banked_pct"], "100.000000000")

    def test_selective_function_bank_rejects_nonexact_function(self) -> None:
        row = sample_current(99.999)
        identity = row.target.image, row.target.va
        with self.assertRaisesRegex(ValueError, "not exact"):
            _bank_rows([row], {}, selected_functions=(identity,))

    @kf2_images
    def test_bank_function_selector_uses_image_and_address(self) -> None:
        self.assertEqual(
            _bank_functions(["game:0x80010000", "open:0x80020000"]),
            (("GAME.EXE", 0x80010000), ("OPEN.EXE", 0x80020000)),
        )

    def test_bank_function_selector_rejects_missing_image(self) -> None:
        with self.assertRaisesRegex(ValueError, "expected IMAGE:VA"):
            _bank_functions(["0x80010000"])


def neighbour_current(percent: float | None) -> Current:
    """A second GAME.EXE function in its own unit, beside `sample_current`."""
    function = Function(
        "GAME.EXE", 0x80010010, 16, 16, 1, "neighbour", "test", "test"
    )
    unit = Unit(
        "game_neighbour",
        "GAME.EXE",
        "src/game/neighbour.c",
        "probe-gcc272cdk-o2-g0",
        (function,),
    )
    return Current(
        Target("GAME.EXE", function.va, function.symbol, function.body_size),
        unit,
        "c" * 64,
        percent,
        percent is not None,
        percent is not None,
    )


def banked_row(row: Current, *, image: str | None = None, va: int | None = None,
               ) -> dict[str, str]:
    return {
        "image": image or row.target.image,
        "va": hex(row.target.va if va is None else va),
        "unit": row.unit.unit,
        "name": row.target.name,
        "input_sha256": row.input_sha256,
        "best_pct": "100.000000000",
        "hist_pct": "100.000000000",
        "banked_pct": "100.000000000",
        "code_size": "16",
    }


class BankLedgerTests(unittest.TestCase):
    """`kf bank` end to end: the ledger file, the README refresh, the exit code.

    A script that builds its `--function` list from stale output and finds it
    empty runs a bare `kf bank`, which rewrites the whole ledger from current
    scores. Without scores that used to empty the ledger and exit 0.
    """

    def _run(self, rows, baseline, argv, *, universe_extra=()):
        universe = {(row.target.image, row.target.va): row.target for row in rows}
        universe.update({identity: None for identity in universe_extra})
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "config" / "match_baseline.tsv"
            path.parent.mkdir()
            progress.write_tsv(path, progress.BASELINE_FIELDS, baseline, ("fixture",))
            before = path.read_bytes()
            stdout, stderr = io.StringIO(), io.StringIO()
            with (
                mock.patch.object(progress, "REPO", root),
                mock.patch.object(progress, "BASELINE", path),
                mock.patch.object(progress, "_dirty_inputs", return_value=[]),
                mock.patch.object(progress, "current_state",
                                  return_value=(STARTED_GAME, universe, rows, [])),
                mock.patch("scripts.kf.readme.refresh", return_value=True) as refresh,
                contextlib.redirect_stdout(stdout),
                contextlib.redirect_stderr(stderr),
            ):
                code = cli_main(["bank", *argv])
            after = path.read_bytes()
            _fields, written = progress.read_tsv(path)
        return SimpleNamespace(
            code=code, unchanged=before == after, refreshed=refresh.called,
            rows={(row["image"], int(row["va"], 16)): row for row in written},
            stdout=stdout.getvalue(), stderr=stderr.getvalue(),
        )

    def test_bare_bank_without_scores_refuses_and_keeps_the_ledger(self) -> None:
        rows = [sample_current(None), neighbour_current(None)]
        result = self._run(rows, [banked_row(row) for row in rows], [])
        self.assertEqual(result.code, 1)
        self.assertTrue(result.unchanged)
        self.assertFalse(result.refreshed)
        self.assertIn("no function has a current score", result.stderr)
        self.assertIn("2 banked row(s)", result.stderr)

    @kf2_images
    def test_bare_bank_refuses_to_drop_a_manifested_unscored_row(self) -> None:
        exact, unscored = sample_current(100.0), neighbour_current(None)
        result = self._run(
            [exact, unscored], [banked_row(exact), banked_row(unscored)], [])
        self.assertEqual(result.code, 1)
        self.assertTrue(result.unchanged)
        self.assertFalse(result.refreshed)
        self.assertIn("1 banked function(s)", result.stderr)
        self.assertIn("game:0x80010010", result.stderr)

    @kf2_images
    def test_bare_bank_rewrites_every_scored_row(self) -> None:
        exact, partial = sample_current(100.0), neighbour_current(90.0)
        old = banked_row(exact)
        old["input_sha256"] = "b" * 64
        # A banked function no longer in the manifest is still dropped: that
        # is a real loss, not a missing score.
        gone = banked_row(exact, image="OPEN.EXE", va=0x80020000)
        result = self._run(
            [exact, partial], [old, gone], [],
            universe_extra=[("OPEN.EXE", 0x80020000)],
        )
        self.assertEqual(result.code, 0, result.stderr)
        self.assertTrue(result.refreshed)
        self.assertEqual(set(result.rows), {
            ("GAME.EXE", 0x80010000), ("GAME.EXE", 0x80010010),
        })
        self.assertEqual(result.rows[("GAME.EXE", 0x80010000)]["input_sha256"], "a" * 64)
        self.assertEqual(result.rows[("GAME.EXE", 0x80010010)]["banked_pct"], "90.000000000")
        self.assertIn("banked 2 scored function(s)", result.stdout)

    @kf2_images
    def test_function_bank_beside_unscored_rows_keeps_them(self) -> None:
        exact, unscored = sample_current(100.0), neighbour_current(None)
        kept = banked_row(unscored)
        result = self._run(
            [exact, unscored], [kept], ["--function", "game:0x80010000"])
        self.assertEqual(result.code, 0, result.stderr)
        self.assertTrue(result.refreshed)
        self.assertEqual(result.rows[("GAME.EXE", 0x80010010)], kept)
        self.assertEqual(
            result.rows[("GAME.EXE", 0x80010000)]["banked_pct"], "100.000000000")
        self.assertIn("banked 1 selected exact function(s)", result.stdout)

    @kf2_images
    def test_unmatched_function_selection_refuses_and_keeps_the_ledger(self) -> None:
        exact, unscored = sample_current(100.0), neighbour_current(None)
        result = self._run(
            [exact, unscored], [banked_row(unscored)], ["--function", "game:0x80030000"])
        self.assertEqual(result.code, 1)
        self.assertTrue(result.unchanged)
        self.assertIn("unknown bank function(s)", result.stderr)


class AnalyzeKeepsGoingTests(unittest.TestCase):
    """`kf analyze` checks every image even after one image fails."""

    GRAPH = "\n".join((
        "rule run",
        "  command = $cmd",
        "  description = $desc",
        "build a.stamp: run",
        "  cmd = false",
        "  desc = check A",
        "build b.stamp: run",
        "  cmd = touch b.stamp",
        "  desc = check B",
        "build c.stamp: run",
        "  cmd = false",
        "  desc = check C",
        "build all: phony a.stamp b.stamp c.stamp",
        "",
    ))

    def _project(self, root: Path):
        (root / "build").mkdir()
        ninja = root / "build" / "build.ninja"
        ninja.write_text(self.GRAPH)
        return mock.patch.multiple(graph, NINJA=ninja, REPO=root)

    @unittest.skipUnless(shutil.which("ninja"), "ninja required")
    def test_keep_going_runs_every_edge_after_a_failure(self) -> None:
        with tempfile.TemporaryDirectory() as directory, self._project(Path(directory)):
            root = Path(directory)
            self.assertNotEqual(graph.run_ninja(["all"], jobs=1, keep_going=True), 0)
            self.assertTrue((root / "b.stamp").is_file())

    @unittest.skipUnless(shutil.which("ninja"), "ninja required")
    def test_default_ninja_run_stops_at_the_first_failure(self) -> None:
        with tempfile.TemporaryDirectory() as directory, self._project(Path(directory)):
            graph.run_ninja(["all"], jobs=1)
            self.assertFalse((Path(directory) / "b.stamp").is_file())

    def test_check_edge_marks_a_failure_and_clears_it_on_success(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            baseline = root / "baseline.tsv"
            baseline.write_text("")
            stamp = root / "objdiff" / "st" / ".verify.stamp"
            with (
                mock.patch.object(graph, "BUILD", root),
                mock.patch.object(graph, "BASELINE", baseline),
            ):
                (root / "objdiff").mkdir()
                (root / "objdiff" / "report.json").write_text("{}")
                with mock.patch("scripts.kf.progress.check", return_value=1):
                    self.assertEqual(graph.edge_check("ST.EXE", stamp), 1)
                self.assertTrue(graph.check_failure_marker("ST.EXE").is_file())
                self.assertFalse(stamp.exists())
                with mock.patch("scripts.kf.progress.check", return_value=0):
                    self.assertEqual(graph.edge_check("ST.EXE", stamp), 0)
                self.assertFalse(graph.check_failure_marker("ST.EXE").exists())
                self.assertTrue(stamp.is_file())

    def test_analyze_keeps_going_and_names_every_failed_image(self) -> None:
        from scripts.kf import cli

        args = cli.parser().parse_args(["analyze"])
        with (
            mock.patch.object(cli, "configure_if_needed"),
            mock.patch.object(cli, "clear_check_failures") as clear,
            mock.patch.object(cli, "run_ninja", return_value=1) as run,
            mock.patch.object(cli, "failed_checks", return_value=["ST.EXE", "VS.EXE"]),
            mock.patch("builtins.print") as printed,
        ):
            self.assertEqual(cli._analyze(args), 1)
        self.assertTrue(run.call_args.kwargs["keep_going"])
        self.assertEqual(tuple(clear.call_args.args[0]), tuple(IMAGE_LAYOUTS))
        text = "\n".join(str(call.args[0]) for call in printed.call_args_list)
        self.assertIn("2 image check(s) failed: st, vs", text)

    def test_failed_checks_reads_the_markers(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            with mock.patch.object(graph, "BUILD", Path(directory)):
                marker = graph.check_failure_marker("VS.EXE")
                marker.parent.mkdir(parents=True)
                marker.write_text("1\n")
                self.assertEqual(graph.failed_checks(("ST.EXE", "VS.EXE")), ["VS.EXE"])
                graph.clear_check_failures(("ST.EXE", "VS.EXE"))
                self.assertEqual(graph.failed_checks(("ST.EXE", "VS.EXE")), [])


class GraphTests(unittest.TestCase):
    def test_reports_and_checks_depend_directly_on_toolchain_identity(self) -> None:
        with (
            mock.patch.object(graph, "configured_retail_dir", return_value=Path("/retail")),
            mock.patch.object(graph, "_prune_orphans", return_value=0),
            mock.patch.object(graph, "_write_if_changed"),
            mock.patch.object(graph, "generate_clangd"),
            mock.patch.object(graph, "_write_generator") as write,
        ):
            graph.emit()
        lines = write.call_args.args[1].splitlines()
        for rule, count in (("report", 1), ("check", len(IMAGE_LAYOUTS))):
            edges = [line for line in lines if f": {rule} " in line]
            self.assertEqual(len(edges), count)
            for edge in edges:
                self.assertIn("build/gen/toolchain.id", edge.split(" | ")[1].split())

    def test_generator_inputs_come_from_its_depfile(self) -> None:
        with (
            mock.patch.object(graph, "configured_retail_dir", return_value=Path("/retail")),
            mock.patch.object(graph, "_prune_orphans", return_value=0),
            mock.patch.object(graph, "_write_if_changed") as write_if_changed,
            mock.patch.object(graph, "generate_clangd"),
            mock.patch.object(graph, "_write_generator") as write,
        ):
            graph.emit()
        lines = write.call_args.args[1].splitlines()
        self.assertIn("build build/build.ninja: configure", lines)
        rule = lines.index("rule configure")
        self.assertIn("  depfile = build/build.ninja.d", lines[rule:rule + 6])
        depfiles = [call.args[1] for call in write_if_changed.call_args_list
                    if call.args[0] == graph.NINJA_DEPFILE]
        self.assertEqual(len(depfiles), 1)
        self.assertTrue(depfiles[0].startswith("build/build.ninja: \\\n"))
        self.assertIn("  config/images.toml \\", depfiles[0].splitlines())

    def test_deleted_generator_input_forces_regeneration(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            depfile = root / "build/build.ninja.d"
            (root / "include/a b").mkdir(parents=True)
            for name in ("include/a b/x.h", "include/y$.h"):
                (root / name).write_text("\n")
            with (
                mock.patch.object(graph, "REPO", root),
                mock.patch.object(graph, "NINJA_DEPFILE", depfile),
            ):
                self.assertTrue(graph._generator_input_missing())
                graph._write_depfile(depfile, "build/build.ninja",
                                     ["include/a b/x.h", "include/y$.h"])
                self.assertEqual(graph._depfile_inputs(depfile),
                                 ["include/a b/x.h", "include/y$.h"])
                self.assertFalse(graph._generator_input_missing())
                (root / "include/a b/x.h").unlink()
                self.assertTrue(graph._generator_input_missing())

    def test_status_labels_stale_scores(self) -> None:
        import contextlib
        import io

        summary = {"eligible_functions": 1, "manifested_functions": 1,
                   "compiled_functions": 1, "scored_functions": 1, "exact_functions": 1,
                   "coverage_percent": 100.0, "fuzzy_started_percent": 100.0}
        document = {"exact_threshold": 100.0, "images": {"psx": summary}, "total": summary,
                    "changes": {}, "stale": ["psx"],
                    "vendored_verification": {"functions": 0}}
        failure = "PSX.EXE: report is stale: 1 unit(s) changed since they were compiled"
        stdout, stderr = io.StringIO(), io.StringIO()
        with (
            mock.patch.object(progress, "snapshot", return_value=(document, [failure])),
            contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr),
        ):
            progress.print_status(("PSX.EXE",))
        lines = stdout.getvalue().splitlines()
        self.assertTrue(lines[0].startswith("STALE: the psx scores"))
        self.assertTrue(next(line for line in lines if line.startswith("psx")).endswith("STALE"))
        self.assertIn(failure, stderr.getvalue())

    def test_compiled_inputs_are_read_from_the_object_stamp(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            base = Path(directory) / "unit.o"
            unit = sample_current(100).unit
            with mock.patch.object(progress, "_base_path", return_value=base):
                self.assertIsNone(progress._compiled_inputs(unit))
                graph.input_stamp(base).write_text("b" * 64 + "\n")
                self.assertEqual(progress._compiled_inputs(unit), "b" * 64)

    def test_nested_semantic_evidence_is_a_build_dependency(self) -> None:
        self.assertIn("scripts/kf/sema/evidence.py", _script_inputs())
        self.assertIn("scripts/kf/data_reachability.py", _script_inputs())

    def test_ninja_paths_escape_spaces_and_colons(self) -> None:
        lines = _build_line("build/a b", "rule", inputs=["C:/retail/GAME.EXE"])
        self.assertEqual(lines, ["build build/a$ b: rule C$:/retail/GAME.EXE"])

    def test_empty_objdiff_project_gets_zero_report(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "objdiff.json").write_text(json.dumps({"units": []}))
            report = generate_report(root)
            document = json.loads(report.read_text())
            self.assertEqual(document["units"], [])
            self.assertEqual(document["measures"]["total_code"], "0")

    def test_generator_rewrite_advances_identical_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "build.ninja"
            path.write_text("same\n")
            os.utime(path, ns=(1_000_000_000, 1_000_000_000))
            _write_generator(path, "same\n")
            self.assertGreater(path.stat().st_mtime_ns, 1_000_000_000)


class ReadmeTests(unittest.TestCase):
    @kf2_images
    def test_generated_block_contains_all_four_images(self) -> None:
        summary = {
            "eligible_functions": 1,
            "manifested_functions": 0,
            "exact_functions": 0,
            "coverage_percent": 0.0,
            "fuzzy_overall_percent": 0.0,
        }
        document = {
            "images": {key: dict(summary) for key in ("psx", "game", "open", "end")},
            "total": dict(summary),
        }
        block = render_block(document)
        self.assertIn("`PSX.EXE`", block)
        self.assertIn("`GAME.EXE`", block)
        self.assertIn("`OPEN.EXE`", block)
        self.assertIn("`END.EXE`", block)
        self.assertIn("Exact requires 100%", block)

    def test_replacement_preserves_everything_outside_markers(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "README.md"
            path.write_text(f"# Intro\n\n{START}\nold\n{END}\n\n## Tail\n")
            self.assertTrue(write_block(f"{START}\nnew\n{END}", path))
            self.assertEqual(
                path.read_text(),
                f"# Intro\n\n{START}\nnew\n{END}\n\n## Tail\n",
            )


if __name__ == "__main__":
    unittest.main()
