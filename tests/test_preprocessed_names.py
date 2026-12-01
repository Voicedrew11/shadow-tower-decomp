from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from scripts.psxbuild.sdk import (
    ASPSX_FILE_NAME_LIMIT,
    ASPSX_MAX_FILE_NAME,
    check_file_names,
    compile_c,
    normalize_line_markers,
    preprocessor_command,
)


class LineMarkerTests(unittest.TestCase):
    def test_nested_fragment_names_are_normalized(self) -> None:
        text = (b'# 1 "src/units/st/render.c"\n'
                b'# 1 "src/units/st/../../game/gfx/../anim/anim.c" 1\n'
                b'int x = 1; char *s = "# 1 \\"a/../b\\"";\n'
                b'# 9 "./src/units/st/render.c" 2\n'
                b'#line 4 "src//lib/x.inc"\n')
        self.assertEqual(normalize_line_markers(text),
                         b'# 1 "src/units/st/render.c"\n'
                         b'# 1 "src/game/anim/anim.c" 1\n'
                         b'int x = 1; char *s = "# 1 \\"a/../b\\"";\n'
                         b'# 9 "src/units/st/render.c" 2\n'
                         b'#line 4 "src/lib/x.inc"\n')

    def test_clean_names_are_untouched(self) -> None:
        text = b'# 1 "src/st/main.c"\n# 1 "/nix/store/x-psyq/include/LIBGPU.H" 1\nint y;\n'
        self.assertEqual(normalize_line_markers(text), text)

    def test_code_files_are_bounded_in_full_headers_by_basename(self) -> None:
        deep = 'd/' * 200 + 'x.h'
        check_file_names(f'# 1 "src/a.c"\n# 1 "{deep}" 1\n'.encode())
        main = 'm' * (ASPSX_FILE_NAME_LIMIT - 2) + '.c'
        check_file_names(f'# 1 "{main}"\n'.encode())
        with self.assertRaisesRegex(ValueError, 'records at most'):
            check_file_names(f'# 1 "{main}x"\n'.encode())
        with self.assertRaisesRegex(ValueError, 'records at most'):
            check_file_names(f'# 1 "a.c"\n# 1 "{"f/" * 130}x.c" 1\n'.encode())
        with self.assertRaisesRegex(ValueError, 'records at most'):
            check_file_names(f'# 1 "a.c"\n# 1 "d/{"h" * 300}.h" 1\n'.encode())
        self.assertEqual(ASPSX_MAX_FILE_NAME, ASPSX_FILE_NAME_LIMIT)

    def test_preprocessor_command_spells_the_source_relative(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            command = preprocessor_command(root / 'src/units/st/x.c', compiler='gcc272cdk-native',
                                           include_dirs=(root / 'include',), defines=('VS_EXE',),
                                           cwd=root)
        self.assertEqual(command[:4], ['cpppsx-272cdk', '-lang-c', '-undef', '-nostdinc'])
        self.assertEqual(command[-2:], ['-DVS_EXE', 'src/units/st/x.c'])

    def test_compile_c_writes_normalized_preprocessed_text(self) -> None:
        calls = []

        def run(arguments, *, environment=None):
            calls.append(arguments)
            if arguments[0].startswith('cpp'):
                return b'# 1 "src/units/st/x.c"\n# 1 "src/units/st/../../game/y.c" 1\nint y;\n'
            Path(arguments[-1]).write_bytes(b'\t.text\n')
            return b''

        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            compile_c(root / 'x.c', root, 'UNIT', compiler='gcc272cdk-native', optimization='O2',
                      small_data=0, include_dirs=(), run=run)
            self.assertEqual((root / 'UNIT.I').read_bytes(),
                             b'# 1 "src/units/st/x.c"\n# 1 "src/game/y.c" 1\nint y;\n')
        self.assertEqual(len(calls), 2)


if __name__ == '__main__':
    unittest.main()
