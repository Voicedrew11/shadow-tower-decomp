"""Unit sources: one file, or a list the build joins into one translation unit."""

from __future__ import annotations

import shutil
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from scripts.kf import manifest as manifest_module
from scripts.kf.fragments import joined_text
from scripts.kf.hypotheses import function_source, include_chain, materialize
from scripts.kf.manifest import (
    _check_path_lengths,
    _max_source_path,
    _check_source_tree,
    _source_users,
    load,
)
from scripts.kf.model import scan_source, source_lines
from scripts.kf.paths import BUILD, REPO


def _tree(root: Path, files: dict[str, str]) -> dict[str, Path]:
    paths = {}
    for name, text in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
        paths[name] = path
    return paths


# A joined unit's generated unity file and its three listed sources.
UNITY = 'build/gen/tu/st/sample.c'
LISTED = ['src/game/a.c', 'src/game/inner/c.c', 'src/game/b.c']
FILES = {
    UNITY: joined_text(UNITY, LISTED),
    'src/game/a.c': '#include <kf/lib/address.h>\nRODATA(0x80011000, 0x10)\n'
                    'ADDRESS(0x80010000, 0x10)\nvoid a(void) {}\n',
    'src/game/inner/c.c': 'ADDRESS(0x80010010, 0x10)\nvoid c(void) { }\n',
    'src/game/b.c': 'ADDRESS(0x80010020, 0x10)\nvoid b(void) {}\n',
}


class SourceRuleTests(unittest.TestCase):
    def setUp(self) -> None:
        self.directory = tempfile.TemporaryDirectory(prefix="kf-layout-")
        self.root = Path(self.directory.name)
        self.paths = _tree(self.root, FILES)

    def tearDown(self) -> None:
        self.directory.cleanup()

    def _row(self, unit: str, image: str, *names: str):
        return unit, image, tuple(self.paths[name] for name in names)

    def test_each_listed_source_maps_to_its_units(self) -> None:
        other = _tree(self.root, {'src/versus/d.c': 'int d;\n'})
        self.paths.update(other)
        users = _source_users(Path("units.toml"), [
            self._row("st.sample", "ST.EXE", *LISTED),
            self._row("vs.sample", "VS.EXE", 'src/versus/d.c', 'src/game/a.c')], self.root)
        self.assertEqual(
            {path.relative_to(self.root.resolve()).as_posix(): names
             for path, names in users.items()},
            {'src/game/a.c': ['st.sample', 'vs.sample'], 'src/game/inner/c.c': ['st.sample'],
             'src/game/b.c': ['st.sample'], 'src/versus/d.c': ['vs.sample']})

    def test_one_unit_per_image(self) -> None:
        with self.assertRaisesRegex(ValueError, 'listed by 2 ST.EXE units'):
            _source_users(Path("units.toml"), [
                self._row("st.sample", "ST.EXE", *LISTED),
                self._row("st.other", "ST.EXE", 'src/game/b.c')], self.root)

    def test_a_unit_lists_a_file_once(self) -> None:
        with self.assertRaisesRegex(ValueError, "unit 'st.sample' lists src/game/a.c twice"):
            _source_users(Path("units.toml"), [
                self._row("st.sample", "ST.EXE", 'src/game/a.c', 'src/game/b.c',
                          'src/game/a.c')], self.root)

    def test_no_source_includes_c_text(self) -> None:
        self.paths['src/game/b.c'].write_text('#include "inner/c.c" /* a comment */\n')
        with self.assertRaisesRegex(ValueError, r"src/game/b.c:1: includes the C file "
                                                r"'inner/c.c'"):
            _source_users(Path("units.toml"), [self._row("st.b", "ST.EXE", 'src/game/b.c')],
                          self.root)
        # A header include is fine.
        self.paths['src/game/b.c'].write_text('#include "../../include/x.h"\n')
        _source_users(Path("units.toml"), [self._row("st.b", "ST.EXE", 'src/game/b.c')],
                      self.root)

    def test_orphan_c_files_are_rejected(self) -> None:
        _check_source_tree(set(LISTED), self.root)
        # Disposable dot-file copies are not sources.
        (self.root / 'src/game/.kf-hyp-1-0001-a.c').write_text('')
        _check_source_tree(set(LISTED), self.root)
        (self.root / 'src/game/dead.c').write_text('')
        (self.root / 'src/lib').mkdir()
        (self.root / 'src/lib/old.inc').write_text('')
        with self.assertRaisesRegex(ValueError, 'src/game/dead.c, src/lib/old.inc'):
            _check_source_tree(set(LISTED), self.root)

    def test_path_length_limit_comes_from_the_assembler_probe(self) -> None:
        paths = ['src/game/a.c', 'src/maps/142_lingering_curse_layer/creature_step.c']
        _check_path_lengths(paths)
        with mock.patch.object(manifest_module, "_max_source_path", return_value=40), \
                self.assertRaisesRegex(ValueError, "40-character .*lingering"):
            _check_path_lengths(paths)

    def test_path_length_lint_uses_the_assembler_limit(self) -> None:
        # The lint reads scripts.psxbuild.sdk's probed limit, unmocked.
        from scripts.psxbuild.sdk import ASPSX_FILE_NAME_LIMIT

        self.assertEqual(_max_source_path(), ASPSX_FILE_NAME_LIMIT)
        fits = 'src/' + 'a' * (ASPSX_FILE_NAME_LIMIT - 6) + '.c'
        self.assertEqual(len(fits), ASPSX_FILE_NAME_LIMIT)
        _check_path_lengths([fits])
        with self.assertRaisesRegex(ValueError, f"{ASPSX_FILE_NAME_LIMIT}-character"):
            _check_path_lengths([fits[:-2] + 'a.c'])

    def test_unity_file_reads_the_listed_sources_in_order(self) -> None:
        claims, _data = scan_source(self.paths[UNITY])
        self.assertEqual([claim.name for claim in claims], ['a', 'c', 'b'])

    def test_range_claims_stay_in_the_first_listed_source(self) -> None:
        self.paths['src/game/b.c'].write_text('SDATA(0x80080000, 0x4)\n'
                                              + FILES['src/game/b.c'])
        with self.assertRaisesRegex(ValueError, r"src/game/b.c:1: range claims"):
            scan_source(self.paths[UNITY])

    def test_image_qualified_range_claims_belong_to_their_image(self) -> None:
        self.paths['src/game/b.c'].write_text('RODATA_AT("ST", 0x80011010, 0x8)\n'
                                              + FILES['src/game/b.c'])
        # Another image's line in a later source is not this unit's.
        scan_source(self.paths[UNITY], image="VS")
        with self.assertRaisesRegex(ValueError, r"src/game/b.c:1: range claims"):
            scan_source(self.paths[UNITY], image="ST")

    def test_shared_source_data_needs_its_image(self) -> None:
        self.paths['src/game/b.c'].write_text('DATA(0x80030000, 4, ".data")\nint b = 0;\n')
        _claims, data = scan_source(self.paths[UNITY])
        self.assertEqual([(d.name, d.image, d.source) for d in data],
                         [('b', None, self.paths['src/game/b.c'])])
        with self.assertRaisesRegex(ValueError, 'image-qualified DATA_AT'):
            scan_source(self.paths[UNITY],
                        shared_fragments=frozenset({self.paths['src/game/b.c'].resolve()}))


class HypothesisSourceTests(unittest.TestCase):
    def test_edits_go_to_a_disposable_copy_reached_from_a_disposable_unity_file(self) -> None:
        with tempfile.TemporaryDirectory(prefix="kf-layout-") as directory:
            root = Path(directory)
            paths = _tree(root, FILES)
            unity = paths[UNITY]
            part = function_source(unity, 'c')
            self.assertEqual(part, paths['src/game/inner/c.c'])
            self.assertEqual(function_source(unity, 'missing'), unity)
            chain = include_chain(unity, part)
            self.assertEqual([(edge.includer, edge.line) for edge in chain], [(unity, 4)])
            scratch = root / 'scratch'
            scratch.mkdir()
            written: list[Path] = []
            copy = materialize(chain, b'ADDRESS(0x80010010, 0x10)\nvoid c(void) { edited(); }\n',
                               scratch, '7-0001', written)
            self.assertEqual(copy, scratch / 'sample.c')
            self.assertEqual([path.name for path in written], ['.kf-hyp-7-0001-c.c'])
            text = [line for line, _path, _line in
                    source_lines(copy, include_dirs=(unity.parent,))]
            self.assertIn('void c(void) { edited(); }', text)
            self.assertIn('void a(void) {}', text)
            # The configured files are untouched.
            self.assertEqual(unity.read_text(), FILES[UNITY])
            self.assertEqual(paths['src/game/inner/c.c'].read_text(),
                             FILES['src/game/inner/c.c'])


class PrivateFragmentManifestTests(unittest.TestCase):
    """load() binds plain DATA() in a source one unit compiles."""

    MANIFEST = """
[profiles.p]
language = "c"
compiler = "gcc272cdk-native"
optimization = "O2"
small_data = 8
aspsx_version = "2.79"
cc1_flags = []
"""
    FRAGMENT = '#include <frontend/opening/state.h>\n\nDATA(0x8001f7ec, 0x4, ".sbss")\nint opening_state;\n'

    def setUp(self) -> None:
        self.root = BUILD / "test-layout-fragments"
        shutil.rmtree(self.root, ignore_errors=True)
        _tree(self.root, {'game/state.c': self.FRAGMENT})

    def tearDown(self) -> None:
        shutil.rmtree(self.root, ignore_errors=True)

    def _load(self, *units: tuple[str, str, str]):
        text = self.MANIFEST + "".join(
            f'\n[[unit]]\nunit = "{unit}"\nimage = "{image}"\n'
            f'source = "{(self.root / source).relative_to(REPO).as_posix()}"\nprofile = "p"\n'
            for unit, image, source in units)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "units.toml"
            path.write_text(text)
            return load(path)

    def test_private_fragment_owns_its_data(self) -> None:
        manifest = self._load(("optxt.state", "OPTXT.EXE", "game/state.c"))
        (unit,) = manifest.units
        self.assertEqual([(datum.va, datum.symbol) for datum in unit.data],
                         [(0x8001F7EC, "opening_state")])

    def test_shared_fragment_must_qualify_its_data(self) -> None:
        with self.assertRaisesRegex(ValueError, 'image-qualified DATA_AT'):
            self._load(("optxt.state", "OPTXT.EXE", "game/state.c"),
                       ("end.state", "END.EXE", "game/state.c"))


if __name__ == "__main__":
    unittest.main()
