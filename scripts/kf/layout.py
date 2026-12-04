"""Source layout tool: token-identity snapshots of every unit.

`kf layout` checks that moving code between files, or regrouping a joined
unit's ``sources`` list, changes no compiled byte:

``snapshot [--ref REV]``
    Preprocess every unit of ``config/units.toml`` (at REV, or the working
    tree) exactly as the build does and store each unit's normalized token
    stream under ``build/layout/snapshot``.
``verify``
    Preprocess the working tree again and compare each unit's token stream
    with the snapshot; the first differing token is reported with the file and
    line it now comes from.
``trim-includes [--check] [--effective]``
    Drop the header include lines a fragment does not use, by a Clang pass
    over each unit (`scripts.kf.trim_includes`). By default only lines an
    include guard already skips in every including unit go, so ``verify``
    still holds.

Token normalization (what `snapshot` and `verify` compare)
----------------------------------------------------------
The preprocessed text (``cpp`` output, the ``.I`` file cc1 reads) is reduced
to its sequence of C preprocessing tokens:

1. Line markers (``# 12 "src/st/x.c" 2``, ``#line``) are dropped. They only
   tell cc1 which file and line the following text came from; with ``-g`` cc1
   turns them into ``.file``/``.loc`` debug directives, which ASPSX writes as
   debug records into the ``.OBJ`` and PSYLINK copies into the ``.SYM`` file,
   never into a linked image. Moving code between files changes exactly these.
2. Backslash-newline pairs are spliced (C translation phase 2; cpp already
   did this, so it is a no-op kept for robustness).
3. The text is split into identifiers, pp-numbers, string and character
   literals, and punctuators. Whitespace and newlines between tokens are
   dropped: the C grammar cc1 parses is defined on tokens. Every token is kept
   byte-for-byte as spelled (``0x10`` and ``16`` differ, escape spellings in
   literals differ), so a difference the compiler could see is never hidden.
4. Directive lines cpp passes through (``#pragma``, ``#ident``) are kept as
   one token each, with internal whitespace collapsed: they are
   line-delimited, so their extent must stay visible.

What the normalization deliberately ignores is therefore only the position of
code (file name and line number). The residual risk is GCC's line notes at
``-g`` influencing code generation; GCC treats them as notes that must not
change code, and the full-build hash gate (section 2 of the plan) remains the
final check after every stage.
"""

from __future__ import annotations

import argparse
import concurrent.futures
import gzip
import hashlib
import io
import json
import os
import posixpath
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import tomllib
from dataclasses import dataclass
from pathlib import Path

from scripts.kf.fragments import joined_path, write_joined
from scripts.kf.paths import REPO
from scripts.kf.retail import image_key
from scripts.psxbuild.sdk import preprocessor_command

DEFAULT_SNAPSHOT = Path("build/layout/snapshot")

# --------------------------------------------------------------------------
# Token normalization
# --------------------------------------------------------------------------

LINE_MARKER_RE = re.compile(r'^\s*#\s*(?:line\s+)?\d+(?:\s+"(?:[^"\\]|\\.)*"(?:\s+\d+)*)?\s*$')
TOKEN_RE = re.compile(
    r"""
    (?P<literal>[LuU]?"(?:[^"\\\n]|\\.)*"|[LuU]?'(?:[^'\\\n]|\\.)*')
  | (?P<number>\.?[0-9](?:[eEpP][+-]|[A-Za-z0-9_.])*)
  | (?P<identifier>[A-Za-z_$][A-Za-z0-9_$]*)
  | (?P<punctuator>\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\#\#
                   |[][(){};,.?:~!<>=+\-*/%&|^#\\@`])
  | (?P<space>\s+)
  | (?P<other>.)
    """,
    re.X,
)


@dataclass(frozen=True)
class Token:
    text: str
    path: str = ""
    line: int = 0


def normalize(preprocessed: str, *, origins: bool = False) -> list[Token]:
    """Return the normalized token stream of cpp output (see module docstring)."""
    text = preprocessed.replace("\\\r\n", "").replace("\\\n", "")
    tokens: list[Token] = []
    path, line = "", 0
    for raw in text.splitlines():
        marker = LINE_MARKER_RE.match(raw)
        if marker:
            if origins:
                found = re.search(r'(\d+)(?:\s+"((?:[^"\\]|\\.)*)")?', raw)
                line = int(found.group(1))
                if found.group(2) is not None:
                    path = posixpath.normpath(found.group(2))
            continue
        stripped = raw.strip()
        if stripped.startswith("#"):
            tokens.append(Token(" ".join(stripped.split()), path, line))
        else:
            for match in TOKEN_RE.finditer(raw):
                if match.lastgroup != "space":
                    tokens.append(Token(match.group(), path, line))
        line += 1
    return tokens


def token_digest(tokens: list[str]) -> str:
    return hashlib.sha256("\n".join(tokens).encode("utf-8")).hexdigest()


# --------------------------------------------------------------------------
# Units and preprocessing
# --------------------------------------------------------------------------


@dataclass(frozen=True)
class UnitSpec:
    name: str
    image: str
    source: str
    compiler: str
    defines: tuple[str, ...] = ()


def read_units(root: Path) -> list[UnitSpec]:
    """Units of ``config/units.toml`` with what preprocessing needs."""
    manifest = tomllib.loads((root / "config/units.toml").read_text(encoding="utf-8"))
    profiles = manifest.get("profiles", {})
    units = []
    for row in manifest.get("unit", []):
        profile = profiles[row["profile"]]
        source = row.get("source")
        if source is None:
            # A joined unit compiles its generated unity file (fragments.py).
            source = joined_path(image_key(row["image"]), row["unit"])
            write_joined(root, source, row["sources"])
        units.append(UnitSpec(row["unit"], row["image"], source, profile["compiler"],
                              tuple(row.get("defines", ()))))
    return units


def include_dirs(root: Path) -> tuple[Path, ...]:
    """The build's include path for a tree (graph.edge_compile's order)."""
    directories = [root / "include", root / "vendor/include"]
    if os.environ.get("PSYQ_INCLUDE"):
        directories.append(Path(os.environ["PSYQ_INCLUDE"]))
    return tuple(directories)


def preprocess(root: Path, unit: UnitSpec) -> str:
    """cpp output of one unit, with the build's exact preprocessor command."""
    command = preprocessor_command(root / unit.source, compiler=unit.compiler,
                                   include_dirs=include_dirs(root), defines=unit.defines, cwd=root)
    result = subprocess.run(command, cwd=root, capture_output=True, check=False)
    if result.returncode:
        detail = (result.stderr or result.stdout).decode(errors="replace").strip()
        raise RuntimeError(f"{unit.name}: preprocessing failed: {detail}")
    return result.stdout.decode("latin-1")


def _unit_tokens(root: Path, unit: UnitSpec) -> tuple[str, list[str]]:
    return unit.name, [token.text for token in normalize(preprocess(root, unit))]


def unit_token_streams(root: Path, units: list[UnitSpec], jobs: int) -> dict[str, list[str]]:
    if jobs <= 1:
        return dict(_unit_tokens(root, unit) for unit in units)
    with concurrent.futures.ProcessPoolExecutor(max_workers=jobs) as pool:
        futures = [pool.submit(_unit_tokens, root, unit) for unit in units]
        return dict(future.result() for future in futures)


# --------------------------------------------------------------------------
# snapshot / verify
# --------------------------------------------------------------------------


def _git(root: Path, *arguments: str, binary: bool = False):
    result = subprocess.run(["git", *arguments], cwd=root, capture_output=True, check=False)
    if result.returncode:
        raise RuntimeError(f"git {' '.join(arguments)}: "
                           f"{result.stderr.decode(errors='replace').strip()}")
    return result.stdout if binary else result.stdout.decode().strip()


def export_tree(root: Path, rev: str, target: Path) -> str:
    """Extract the sources a build reads at REV into TARGET; return the commit."""
    commit = _git(root, "rev-parse", "--verify", f"{rev}^{{commit}}")
    archive = _git(root, "archive", "--format=tar", commit, "--", "src", "include",
                   "vendor/include", "config/units.toml", binary=True)
    target.mkdir(parents=True, exist_ok=True)
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        if hasattr(tarfile, "data_filter"):
            tar.extractall(target, filter="data")
        else:  # pragma: no cover - Python < 3.12
            tar.extractall(target)
    return commit


def _tokens_path(directory: Path, unit: str) -> Path:
    return directory / "tokens" / f"{unit}.tok.gz"


def snapshot(root: Path = REPO, *, ref: str | None = None, out: Path | None = None,
             jobs: int = os.cpu_count() or 1, units: list[str] | None = None) -> int:
    out = (root / (out or DEFAULT_SNAPSHOT)).resolve()
    with tempfile.TemporaryDirectory(prefix="kf-layout-ref-") as scratch:
        tree, commit = root, None
        if ref is not None:
            tree = Path(scratch)
            commit = export_tree(root, ref, tree)
        selected = _select(read_units(tree), units)
        streams = unit_token_streams(tree, selected, jobs)
    if out.exists() and units is None:
        shutil.rmtree(out)
    (out / "tokens").mkdir(parents=True, exist_ok=True)
    index_path = out / "snapshot.json"
    index = (json.loads(index_path.read_text()) if units is not None and index_path.is_file()
             else {"units": {}})
    index.update({"ref": ref or "working tree", "commit": commit,
                  "normalization": "kf layout v1: line markers dropped, tokens verbatim"})
    for unit in selected:
        tokens = streams[unit.name]
        with gzip.open(_tokens_path(out, unit.name), "wt", encoding="utf-8") as handle:
            handle.write("\n".join(tokens))
        index["units"][unit.name] = {"source": unit.source, "tokens": len(tokens),
                                     "sha256": token_digest(tokens)}
    index_path.write_text(json.dumps(index, indent=1, sort_keys=True) + "\n")
    print(f"[layout] snapshot: {len(selected)} units of {ref or 'the working tree'}"
          f"{f' ({commit[:10]})' if commit else ''} -> {os.path.relpath(out, root)}")
    return 0


def _select(units: list[UnitSpec], names: list[str] | None) -> list[UnitSpec]:
    if not names:
        return units
    known = {unit.name for unit in units}
    missing = sorted(set(names) - known)
    if missing:
        raise ValueError(f"unknown unit(s): {', '.join(missing)}")
    return [unit for unit in units if unit.name in names]


def first_difference(expected: list[str], actual: list[Token]) -> int:
    for index, (left, right) in enumerate(zip(expected, actual)):
        if left != right.text:
            return index
    return min(len(expected), len(actual))


def _context(tokens: list[str], index: int, width: int = 6) -> str:
    before = tokens[max(0, index - width):index]
    focus = tokens[index] if index < len(tokens) else "<end>"
    after = tokens[index + 1:index + 1 + width]
    return " ".join([*before, f"[{focus}]", *after])


def verify(root: Path = REPO, *, snapshot_dir: Path | None = None,
           jobs: int = os.cpu_count() or 1, units: list[str] | None = None) -> int:
    directory = (root / (snapshot_dir or DEFAULT_SNAPSHOT)).resolve()
    index_path = directory / "snapshot.json"
    if not index_path.is_file():
        raise ValueError(f"no snapshot at {directory}; run `kf layout snapshot --ref REV` first")
    index = json.loads(index_path.read_text())
    expected = index["units"]
    current = _select(read_units(root), units)
    names = {unit.name for unit in current}
    missing = sorted(set(expected) - names) if not units else []
    new = sorted(names - set(expected))
    streams = unit_token_streams(root, [unit for unit in current if unit.name in expected], jobs)
    differing = []
    for unit in current:
        if unit.name not in expected:
            continue
        if token_digest(streams[unit.name]) == expected[unit.name]["sha256"]:
            continue
        differing.append(unit.name)
        with gzip.open(_tokens_path(directory, unit.name), "rt", encoding="utf-8") as handle:
            old = handle.read().split("\n")
        tokens = normalize(preprocess(root, unit), origins=True)
        at = first_difference(old, tokens)
        where = (f"{tokens[at].path}:{tokens[at].line}" if at < len(tokens)
                 else "end of the current stream")
        print(f"[layout] {unit.name}: first difference at token {at} ({where}); "
              f"{len(old)} tokens in the snapshot, {len(tokens)} now")
        print(f"    snapshot: {_context(old, at)}")
        print(f"    current : {_context([token.text for token in tokens], at)}")
    for name in missing:
        print(f"[layout] {name}: in the snapshot but no longer a unit")
    for name in new:
        print(f"[layout] {name}: a unit the snapshot does not have")
    label = index.get("commit") or index.get("ref")
    sys.stdout.flush()
    if differing or missing or new:
        print(f"[layout] verify FAILED against {label}: {len(differing)} differ, "
              f"{len(missing)} missing, {len(new)} new", file=sys.stderr)
        return 1
    print(f"[layout] verify OK: {len(current)} units token-identical to {label}")
    return 0


# --------------------------------------------------------------------------
# trim-includes
# --------------------------------------------------------------------------


def trim_includes(root: Path = REPO, *, units: list[str] | None = None,
                  fragments: list[str] | None = None, effective: bool = False,
                  check: bool = False, jobs: int = os.cpu_count() or 1) -> int:
    """Drop the header includes a fragment does not use (`scripts.kf.trim_includes`)."""
    from scripts.kf.trim_includes import run

    return run(repo=root, units=units, fragments=fragments, effective=effective, check=check,
               jobs=jobs)


# --------------------------------------------------------------------------
# CLI
# --------------------------------------------------------------------------


def parser() -> argparse.ArgumentParser:
    root = argparse.ArgumentParser(prog="kf layout", description=__doc__.split("\n\n")[0])
    subs = root.add_subparsers(dest="command", required=True)
    snap = subs.add_parser("snapshot", help="store per-unit normalized token streams")
    snap.add_argument("--ref", help="git revision to snapshot (default: the working tree)")
    snap.add_argument("--out", type=Path, help=f"snapshot directory (default {DEFAULT_SNAPSHOT})")
    snap.add_argument("--unit", action="append", dest="units", help="only this unit (repeatable)")
    snap.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 1)
    ver = subs.add_parser("verify", help="compare current token streams with the snapshot")
    ver.add_argument("--snapshot", type=Path, help=f"snapshot directory (default {DEFAULT_SNAPSHOT})")
    ver.add_argument("--unit", action="append", dest="units", help="only this unit (repeatable)")
    ver.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 1)
    trim = subs.add_parser("trim-includes", help="drop the headers a fragment does not use")
    trim.add_argument("--unit", action="append", dest="units", help="only this unit (repeatable)")
    trim.add_argument("--fragment", action="append", dest="fragments",
                      help="only this fragment, checkout-relative (repeatable)")
    trim.add_argument("--effective", action="store_true",
                      help="also drop unused lines that bring tokens (experimental: "
                      "breaks compiles today, needs the build gate)")
    trim.add_argument("--check", action="store_true", help="report only; exit 1 if any would go")
    trim.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 1)
    return root


def main(argv: list[str] | None = None) -> int:
    args = parser().parse_args(argv)
    try:
        if args.command == "snapshot":
            return snapshot(REPO, ref=args.ref, out=args.out, jobs=args.jobs, units=args.units)
        if args.command == "verify":
            return verify(REPO, snapshot_dir=args.snapshot, jobs=args.jobs, units=args.units)
        return trim_includes(REPO, units=args.units, fragments=args.fragments,
                             effective=args.effective, check=args.check, jobs=args.jobs)
    except (OSError, RuntimeError, ValueError) as error:
        print(f"kf layout {args.command}: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
