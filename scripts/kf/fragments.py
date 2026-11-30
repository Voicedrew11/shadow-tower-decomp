"""Implementation fragments: repository C text a unit source includes in place.

A unit source (``config/units.toml``) may include other repository files with
quoted ``#include`` lines. A ``.c`` or ``.inc`` target is an implementation
fragment: it is compiled only as part of its includer, at the include's
position, and may itself include further fragments. Paths here are
repository-relative POSIX strings; preprocessor conditions are not
interpreted (no fragment include sits inside one).
"""

from __future__ import annotations

from collections.abc import Callable
from dataclasses import dataclass
import posixpath
import re


QUOTED_INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"\n]+)"')
FRAGMENT_SUFFIXES = (".c", ".inc")
HEADER_ROOTS = ("include/", "vendor/include/")


@dataclass(frozen=True)
class Inclusion:
    """One fragment and the include chain that reaches it.

    ``chain`` runs from the unit source down: each entry is an includer and
    the 1-based line of its ``#include`` of the next file (the last entry's
    include names ``fragment``).
    """

    fragment: str
    chain: tuple[tuple[str, int], ...]


def resolve(includer: str, target: str) -> str:
    """The repository path of a quoted include, relative to its includer."""
    return posixpath.normpath(posixpath.join(posixpath.dirname(includer), target))


def is_header(path: str) -> bool:
    """A project header lives under include/ or vendor/include/; any other
    included repository file is implementation text (a fragment)."""
    return path.startswith(HEADER_ROOTS)


def is_transient(path: str) -> bool:
    """A dot-file (or dot-directory) path is a tool's transient copy, such as
    the `.kf-hyp-*` fragment copies kf hypotheses writes beside the originals;
    it is never project source."""
    return any(part.startswith(".") for part in path.split("/"))


def quoted_includes(text: str) -> list[tuple[int, str]]:
    """``(line, target)`` for every quoted ``#include`` line, in text order."""
    return [(number, match[1])
            for number, line in enumerate(text.splitlines(), 1)
            if (match := QUOTED_INCLUDE_RE.match(line))]


def inclusions(source: str, read: Callable[[str], str | None]) -> tuple[Inclusion, ...]:
    """Every fragment ``source`` reaches, depth first in text order.

    ``read`` returns a repository file's text, or None when it does not
    exist. Targets outside the repository, headers and missing files are not
    fragments; a cyclic include is skipped (the manifest reports it).
    """
    found: list[Inclusion] = []
    texts: dict[str, str | None] = {}

    def text_of(path: str) -> str | None:
        if path not in texts:
            texts[path] = read(path)
        return texts[path]

    def walk(path: str, chain: tuple[tuple[str, int], ...], parents: frozenset[str]) -> None:
        text = text_of(path)
        if text is None:
            return
        for line, target in quoted_includes(text):
            fragment = resolve(path, target)
            if (fragment.startswith("../") or posixpath.isabs(fragment)
                    or not fragment.endswith(FRAGMENT_SUFFIXES) or fragment in parents):
                continue
            if text_of(fragment) is None:
                continue
            here = (*chain, (path, line))
            found.append(Inclusion(fragment, here))
            walk(fragment, here, parents | {fragment})

    walk(source, (), frozenset({source}))
    return tuple(found)


def reachable(sources, read: Callable[[str], str | None]) -> set[str]:
    """The fragments any of ``sources`` reaches."""
    return {inclusion.fragment for source in sources
            for inclusion in inclusions(source, read)}
