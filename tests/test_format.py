from __future__ import annotations

import importlib.util
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from scripts.kf.model import scan_source

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("format_tool", ROOT / "tools/format.py")
fmt = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fmt)


def clang_format() -> str | None:
    path = shutil.which("clang-format")
    if path is None:
        return None
    out = subprocess.run([path, "--version"], capture_output=True, text=True).stdout
    return path if fmt.CLANG_FORMAT_VERSION in out else None


SOURCE = """\
RODATA(0x80012000, 0x10)
SDATA(0x80013000, 0x8)
DATA(0x80014000, 0x4, ".data")
static int counter = 0;
DATA(0x80014004, 0x4, ".data")
int other = 1;
ADDRESS(0x80015000, 0x20)
int add(int a, int b) { if (a) return a + b; return b; }
ADDRESS(0x80015020, 0x8)
void nothing(void) {}
"""


class ClaimItems(unittest.TestCase):
    def test_claims_do_not_start_old_style_parameters(self) -> None:
        toks, _ = fmt.tokenize(SOURCE)
        _, _, items = fmt.blank_rules(toks)
        firsts = [item[2][0] for item in items]
        # two range claims of their own, then each claim with its definition
        self.assertEqual(firsts, ["RODATA", "SDATA", "DATA", "DATA", "ADDRESS", "ADDRESS"])
        self.assertEqual([fmt._item_kind(item[2]) for item in items[:4]],
                         ["claim", "claim", "var", "var"])


@unittest.skipUnless(clang_format(), f"needs clang-format {fmt.CLANG_FORMAT_VERSION}")
class FormatClaims(unittest.TestCase):
    def test_claims_bind_after_formatting(self) -> None:
        with tempfile.TemporaryDirectory() as scratch:
            path = Path(scratch) / "unit.c"
            path.write_text(SOURCE)
            before = scan_source(path)
            out = fmt.format_bytes(SOURCE.encode(), str(ROOT / "src/x.c"), clang_format())
            path.write_bytes(out)
            after = scan_source(path)
            self.assertEqual(out, fmt.format_bytes(out, str(ROOT / "src/x.c"), clang_format()))
        self.assertEqual([(c.va, c.name) for c in before[0]], [(c.va, c.name) for c in after[0]])
        self.assertEqual([(d.va, d.name) for d in before[1]], [(d.va, d.name) for d in after[1]])
        self.assertIn(b"ADDRESS(0x80015000, 0x20)\nint add(int a, int b) {\n", out)


if __name__ == "__main__":
    unittest.main()
