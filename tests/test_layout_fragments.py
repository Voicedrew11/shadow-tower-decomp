"""Unit sources that include `.c` fragments (the src/units/ wrapper layout)."""

from __future__ import annotations

import shutil
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from scripts.kf import manifest as manifest_module
from scripts.kf.hypotheses import function_source, include_chain, materialize
from scripts.kf.manifest import (
    _check_path_lengths,
    _max_source_path,
    _check_source_tree,
    _check_wrapper_path,
    _fragment_users,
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


# A tiny wrapper and its two fragments, one of which nests a third.
WRAPPER = ('#include <kf/lib/address.h>\n'
           '#include "../../game/a.c"\n'
           '#include "../../game/b.c"\n')
FILES = {
    'src/units/st/sample.c': WRAPPER,
    'src/game/a.c': 'ADDRESS(0x80010000, 0x10)\nvoid a(void) {}\n',
    'src/game/b.c': '#include "inner/c.c"\nADDRESS(0x80010020, 0x10)\nvoid b(void) {}\n',
    'src/game/inner/c.c': 'ADDRESS(0x80010010, 0x10)\nvoid c(void) { }\n',
}


class FragmentRuleTests(unittest.TestCase):
    def setUp(self) -> None:
        self.directory = tempfile.TemporaryDirectory(prefix="kf-layout-")
        self.root = Path(self.directory.name)
        self.paths = _tree(self.root, FILES)

    def tearDown(self) -> None:
        self.directory.cleanup()

    def test_each_fragment_maps_to_its_includer(self) -> None:
        users = _fragment_users(Path("units.toml"), [
            ("st.sample", "ST.EXE", self.paths['src/units/st/sample.c'])])
        self.assertEqual(
            {path.relative_to(self.root.resolve()).as_posix(): names
             for path, names in users.items()},
            {'src/game/a.c': ['st.sample'], 'src/game/b.c': ['st.sample'],
             'src/game/inner/c.c': ['st.sample']})

    def test_one_includer_per_image(self) -> None:
        other = _tree(self.root, {'src/units/vs/sample.c': '#include "../../game/a.c"\n',
                                  'src/units/st/other.c': '#include "../../game/a.c"\n'})
        users = _fragment_users(Path("units.toml"), [
            ("st.sample", "ST.EXE", self.paths['src/units/st/sample.c']),
            ("vs.sample", "VS.EXE", other['src/units/vs/sample.c'])])
        self.assertEqual(users[self.paths['src/game/a.c'].resolve()], ['st.sample', 'vs.sample'])
        with self.assertRaisesRegex(ValueError, 'at most one includer per image'):
            _fragment_users(Path("units.toml"), [
                ("st.sample", "ST.EXE", self.paths['src/units/st/sample.c']),
                ("st.other", "ST.EXE", other['src/units/st/other.c'])])

    def test_a_unit_includes_a_fragment_once(self) -> None:
        self.paths['src/game/b.c'].write_text('#include "a.c"\n')
        with self.assertRaisesRegex(ValueError, r"includes \S*src/game/a.c again \(first at "
                                                r"\S*src/units/st/sample.c:2\)"):
            _fragment_users(Path("units.toml"), [
                ("st.sample", "ST.EXE", self.paths['src/units/st/sample.c'])])

    def test_a_file_is_a_unit_source_or_a_fragment(self) -> None:
        with self.assertRaisesRegex(ValueError, "source of unit 'st.a' and a fragment"):
            _fragment_users(Path("units.toml"), [
                ("st.a", "ST.EXE", self.paths['src/game/a.c']),
                ("st.sample", "ST.EXE", self.paths['src/units/st/sample.c'])])

    def test_orphan_c_files_are_rejected(self) -> None:
        fragments = {'src/game/a.c', 'src/game/b.c', 'src/game/inner/c.c'}
        _check_source_tree({'src/units/st/sample.c'}, fragments, self.root)
        # Disposable dot-file copies are not sources.
        (self.root / 'src/game/.kf-hyp-1-0001-a.c').write_text('')
        _check_source_tree({'src/units/st/sample.c'}, fragments, self.root)
        (self.root / 'src/game/dead.c').write_text('')
        (self.root / 'src/lib').mkdir()
        (self.root / 'src/lib/old.inc').write_text('')
        with self.assertRaisesRegex(ValueError, 'src/game/dead.c, src/lib/old.inc'):
            _check_source_tree({'src/units/st/sample.c'}, fragments, self.root)

    def test_wrapper_path_names_the_unit(self) -> None:
        _check_wrapper_path(Path("u"), "st.sample", "ST.EXE", Path("src/units/st/sample.c"))
        _check_wrapper_path(Path("u"), "fdat_012.map_step_creature", "FDAT_012.BIN",
                            Path("src/units/fdat_012/map_step_creature.c"))
        with self.assertRaisesRegex(ValueError, "must be src/units/st/sample.c"):
            _check_wrapper_path(Path("u"), "st.sample", "ST.EXE", Path("src/units/vs/sample.c"))
        # Every unit has a wrapper: old-style src/<image key>/<suffix>.c
        # sources are rejected.
        with self.assertRaisesRegex(ValueError, "must be src/units/st/sample.c"):
            _check_wrapper_path(Path("u"), "st.sample", "ST.EXE", Path("src/st/sample.c"))
        with self.assertRaisesRegex(ValueError, "must be src/units/st/render.c"):
            _check_wrapper_path(Path("u"), "st.render", "ST.EXE", Path("src/st/render.c"))
        with self.assertRaisesRegex(ValueError, "must be src/units/fdat_012/main.c"):
            _check_wrapper_path(Path("u"), "fdat_012.main", "FDAT_012.BIN",
                                Path("src/fdat_012/main.c"))
        with self.assertRaisesRegex(ValueError, "must be src/units/st/render.c"):
            _check_wrapper_path(Path("u"), "st.render", "ST.EXE", Path("src/game/render.c"))
        with mock.patch.object(manifest_module, "REQUIRE_UNIT_WRAPPERS", False):
            _check_wrapper_path(Path("u"), "st.sample", "ST.EXE", Path("src/st/sample.c"))

    def test_path_length_limit_comes_from_the_assembler_probe(self) -> None:
        paths = ['src/game/a.c', 'src/maps/142_lingering_curse_layer/creature_step.c']
        with mock.patch.object(manifest_module, "_max_source_path", return_value=None):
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

    def test_fragment_include_may_carry_a_comment(self) -> None:
        self.paths['src/units/st/sample.c'].write_text(
            WRAPPER.replace('a.c"', 'a.c" /* first */').replace('b.c"', 'b.c" // second'))
        users = _fragment_users(Path("units.toml"), [
            ("st.sample", "ST.EXE", self.paths['src/units/st/sample.c'])])
        self.assertEqual(len(users), 3)
        claims, _data = scan_source(self.paths['src/units/st/sample.c'])
        self.assertEqual([claim.name for claim in claims], ['a', 'c', 'b'])

    def test_shared_fragment_data_needs_its_image(self) -> None:
        self.paths['src/game/a.c'].write_text('DATA(0x80030000, 4, ".data")\nint a = 0;\n')
        wrapper = self.paths['src/units/st/sample.c']
        _claims, data = scan_source(wrapper)
        self.assertEqual([(d.name, d.image, d.source) for d in data],
                         [('a', None, self.paths['src/game/a.c'])])
        with self.assertRaisesRegex(ValueError, 'image-qualified DATA_AT'):
            scan_source(wrapper, shared_fragments=frozenset({self.paths['src/game/a.c'].resolve()}))


class HypothesisFragmentTests(unittest.TestCase):
    def test_edits_go_to_a_disposable_fragment_reached_from_a_disposable_wrapper(self) -> None:
        with tempfile.TemporaryDirectory(prefix="kf-layout-") as directory:
            root = Path(directory)
            paths = _tree(root, FILES)
            wrapper = paths['src/units/st/sample.c']
            fragment = function_source(wrapper, 'c')
            self.assertEqual(fragment, paths['src/game/inner/c.c'])
            self.assertEqual(function_source(wrapper, 'missing'), wrapper)
            chain = include_chain(wrapper, fragment)
            self.assertEqual([(edge.includer, edge.line) for edge in chain],
                             [(wrapper, 3), (paths['src/game/b.c'], 1)])
            scratch = root / 'scratch'
            scratch.mkdir()
            written: list[Path] = []
            copy = materialize(chain, b'ADDRESS(0x80010010, 0x10)\nvoid c(void) { edited(); }\n',
                               scratch, '7-0001', written)
            self.assertEqual(copy, scratch / 'sample.c')
            self.assertEqual(sorted(path.name for path in written),
                             ['.kf-hyp-7-0001-b.c', '.kf-hyp-7-0001-c.c'])
            self.assertIn('#include "../../game/.kf-hyp-7-0001-b.c"', copy.read_text())
            text = [line for line, _path, _line in
                    source_lines(copy, include_dirs=(wrapper.parent,))]
            self.assertIn('void c(void) { edited(); }', text)
            self.assertIn('void a(void) {}', text)
            # The configured files are untouched.
            self.assertEqual(wrapper.read_text(), WRAPPER)
            self.assertEqual(paths['src/game/inner/c.c'].read_text(),
                             FILES['src/game/inner/c.c'])


class PrivateFragmentManifestTests(unittest.TestCase):
    """load() binds plain DATA() in a fragment one unit includes."""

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
        _tree(self.root, {
            'units/optxt/state.c': '#include <kf/lib/address.h>\n#include "../../game/state.c"\n',
            'units/end/state.c': '#include "../../game/state.c"\n',
            'game/state.c': self.FRAGMENT,
        })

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
        manifest = self._load(("optxt.state", "OPTXT.EXE", "units/optxt/state.c"))
        (unit,) = manifest.units
        self.assertEqual([(datum.va, datum.symbol) for datum in unit.data],
                         [(0x8001F7EC, "opening_state")])

    def test_shared_fragment_must_qualify_its_data(self) -> None:
        with self.assertRaisesRegex(ValueError, 'image-qualified DATA_AT'):
            self._load(("optxt.state", "OPTXT.EXE", "units/optxt/state.c"),
                       ("end.state", "END.EXE", "units/end/state.c"))


if __name__ == "__main__":
    unittest.main()
