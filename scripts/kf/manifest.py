"""Load and validate the explicit reconstruction-unit manifest."""

from __future__ import annotations

import re
import tomllib
from collections import Counter
from dataclasses import dataclass, replace
from pathlib import Path

from scripts.kf.delink import Datum, Function, Module, _ranges, load_catalog
from scripts.kf.fragments import orphans as tree_orphans
from scripts.kf.model import (
    Claim,
    DataClaim,
    DataIdentity,
    data_identities,
    identity_names,
    include_edges,
    scan_jumptable_claims,
    scan_rodata_claims,
    scan_sdata_claims,
    scan_source,
    stale_address_names,
    write_bindings,
)
from scripts.kf.paths import REPO, RETAIL_CONFIG, UNITS_MANIFEST
from scripts.kf.retail import IMAGE_LAYOUTS, image_key, read_only_mode


DEFINE_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*(=[A-Za-z0-9_x]+)?")
UNIT_RE = re.compile(r"[a-z0-9][a-z0-9_.-]*$")
LANGUAGE_SUFFIXES = {
    "c": {".c"},
    "assembly": {".s", ".asm"},
}

# Unit sources live at src/units/<image key>/<unit suffix>.c, so the path is
# the unit name. Layout stage 2 moved every unit there except the ones below,
# which keep their old src/<image key>/<unit suffix>.c until their stage.
REQUIRE_UNIT_WRAPPERS = True
UNIT_WRAPPER_ROOT = "src/units"
# TODO(layout stage 3): the 13 split units; delete each name as its split lands.
PENDING_SPLIT_UNITS = frozenset({
    "st.render",
    "st.effect_spawn",
    "st.player",
    "st.objects_ground_items",
    "st.menu",
    "st.menu_equip_arrange",
    "vs.main",
    "vs.menu",
    "vs.cd_queue_gfx",
    "vs.ui",
    "vs.cd_read",
    "vs.fighter_control",
    "vs.effect_spawn_run",
})
# TODO(layout stage 4): the FDAT overlay units (maps/).
PENDING_WRAPPER_IMAGE_PREFIX = "FDAT_"
# Every src/**/*.c (and older *.inc) is a unit source or a fragment a unit
# includes. Stage 2 deleted the two files that predated the rule.
LEGACY_ORPHANS: frozenset[str] = frozenset()


def _max_source_path() -> int | None:
    """Longest repo-relative source/fragment path the pinned assembler takes.

    cc1 writes each file's (normalized) path into the assembly it hands
    ASPSX; KF2's ASPSX 1.07 hung on long names. The 2.79 probe found the
    limit scripts.psxbuild.sdk records as ASPSX_MAX_FILE_NAME (None would
    switch the lint off).
    """
    from scripts.psxbuild import sdk

    limit = getattr(sdk, "ASPSX_MAX_FILE_NAME", None)
    return int(limit) if limit is not None else None


@dataclass(frozen=True)
class Profile:
    name: str
    language: str
    compiler: str
    optimization: str | None
    small_data: int
    aspsx_version: str
    cc1_flags: tuple[str, ...]


# Native compilers. Each is a Decompals old-gcc rebuild of a PSX GCC target
# (gcc241-kit runs the Psy-Q 3.0 kit binary); none is the original Win32 CC1PSX.
C_COMPILERS = ("gcc272cdk-native", "gcc260-native", "gcc257-native", "gcc241-kit")


@dataclass(frozen=True)
class Unit:
    """One reconstructed translation unit: a source and its claimed objects.

    Function claims ascend by address and cover a contiguous retail run. A
    data-only unit has no function claims and does not enter the code ledger.
    """

    unit: str
    image: str
    source: str
    profile: str
    functions: tuple[Function, ...]
    data: tuple[Datum, ...] = ()
    rodata: tuple[int, int] | None = None
    defines: tuple[str, ...] = ()
    scope: str = "decomp"
    # SDATA() literal ranges in ascending order.
    sdata: tuple[tuple[int, int], ...] = ()
    jumptables: tuple[int, int] | None = None
    # A data-only unit listed with `link = "first"` links before the image's
    # code units (see _check_link_order).
    linked_first: bool = False
    # A data-only unit listed with `link = "last"` links after the image's
    # code units although its first datum precedes them.
    linked_last: bool = False

    def __post_init__(self) -> None:
        object.__setattr__(self, "sdata", _ranges(self.sdata))

    def owned_ranges(self) -> tuple[tuple[str, int, int], ...]:
        """The anonymous load ranges the unit claims: (kind, va, size)."""
        return (*((("RODATA", *self.rodata),) if self.rodata else ()),
                *((("JUMPTABLES", *self.jumptables),) if self.jumptables else ()),
                *(("SDATA", va, size) for va, size in self.sdata))

    @property
    def va(self) -> int:
        return self.functions[0].va if self.functions else self.data[0].va

    @property
    def function(self) -> Function:
        return self.functions[0]

    @property
    def image_key(self) -> str:
        return image_key(self.image)

    @property
    def stem(self) -> str:
        prefix = f"{self.image_key}."
        return self.unit[len(prefix):] if self.unit.startswith(prefix) else self.unit

    @property
    def object_name(self) -> str:
        return f"{self.va:08x}_{self.stem}.o"

    @property
    def source_path(self) -> Path:
        return REPO / self.source


@dataclass(frozen=True)
class Manifest:
    profiles: dict[str, Profile]
    units: tuple[Unit, ...]

    def by_name(self) -> dict[str, Unit]:
        return {unit.unit: unit for unit in self.units}

    def modules(self) -> tuple[Module, ...]:
        return tuple(
            Module(
                unit.image,
                unit.unit,
                unit.stem,
                tuple(f.va for f in unit.functions),
                unit.data,
                unit.rodata,
                unit.sdata,
                unit.jumptables,
            )
            for unit in self.units
        )

    def by_identity(self) -> dict[tuple[str, int], Unit]:
        return {
            (unit.image, function.va): unit
            for unit in self.units
            for function in unit.functions
        }


def _profile(name: str, row: object) -> Profile:
    if not isinstance(row, dict):
        raise ValueError(f"profile {name!r} must be a TOML table")
    allowed = {
        "language", "compiler", "optimization", "small_data",
        "aspsx_version", "cc1_flags",
    }
    extra = set(row) - allowed
    if extra:
        raise ValueError(f"profile {name!r} has unknown keys: {sorted(extra)}")
    language = str(row.get("language", ""))
    if language not in LANGUAGE_SUFFIXES:
        raise ValueError(
            f"profile {name!r}: language must be one of {sorted(LANGUAGE_SUFFIXES)}"
        )
    compiler = str(row.get("compiler", ""))
    if language == "c" and compiler not in C_COMPILERS:
        raise ValueError(
            f"profile {name!r}: C compiler must be one of the explicit probes "
            f"{C_COMPILERS}"
        )
    if language == "assembly" and compiler != "aspsx":
        raise ValueError(f"profile {name!r}: assembly compiler must be aspsx")
    optimization = row.get("optimization")
    if language == "c" and optimization not in {"O0", "O1", "O2", "O3"}:
        raise ValueError(f"profile {name!r}: C optimization must be O0..O3")
    if language == "assembly" and optimization is not None:
        raise ValueError(f"profile {name!r}: assembly has no optimization setting")
    small_data = int(row.get("small_data", 0))
    if small_data < 0:
        raise ValueError(f"profile {name!r}: small_data must be non-negative")
    flags = row.get("cc1_flags", [])
    if not isinstance(flags, list) or not all(isinstance(flag, str) for flag in flags):
        raise ValueError(f"profile {name!r}: cc1_flags must be an array of strings")
    return Profile(
        name=name,
        language=language,
        compiler=compiler,
        optimization=str(optimization) if optimization is not None else None,
        small_data=small_data,
        aspsx_version=str(row.get("aspsx_version", "2.79")),
        cc1_flags=tuple(flags),
    )


def _bind_claims(
    path: Path,
    unit: str,
    image: str,
    source: Path,
    claims: tuple[Claim, ...],
    catalog,
    identities: dict[tuple[str, int], str],
    claimed: dict[tuple[str, int], str],
    unit_scope: str = "decomp",
) -> tuple[Function, ...]:
    """Validate one source's claims and return its admitted functions in order."""
    functions: list[Function] = []
    starts = catalog.function_starts[image]
    for claim in claims:
        where = f"{claim.source or source}:{claim.line}"
        function = starts.get(claim.va)
        if function is None:
            raise ValueError(f"{where}: ADDRESS({claim.va:#x}) is not an admitted {image} function")
        if function.scope != unit_scope:
            if function.scope == "vendored":
                raise ValueError(
                    f"{where}: {function.symbol} is vendored library code; "
                    "the unit must declare scope = \"vendored\""
                )
            raise ValueError(
                f"{where}: vendored verification unit claims non-vendored "
                f"function {function.symbol}"
            )
        if function.fragments != 1:
            raise ValueError(f"{where}: {function.symbol} is fragmented")
        if claim.size != function.body_size:
            raise ValueError(
                f"{where}: ADDRESS({claim.va:#x}, {claim.size:#x}) disagrees with the "
                f"admitted body size {function.body_size:#x} of {function.symbol}"
            )
        expected = identities.get((image, claim.va), function.symbol)
        if claim.name != expected:
            raise ValueError(
                f"{where}: ADDRESS({claim.va:#x}) defines {claim.name!r} but the identity "
                f"inventory names it {expected!r}"
            )
        owner = claimed.get((image, claim.va))
        if owner is not None:
            raise ValueError(f"{where}: {function.symbol} is already claimed by unit {owner!r}")
        if functions and function.va <= functions[-1].va:
            raise ValueError(
                f"{where}: ADDRESS({claim.va:#x}) does not ascend after "
                f"{functions[-1].va:#x}; sources follow the linked order"
            )
        claimed[(image, claim.va)] = unit
        functions.append(function)
    # A unit owns a contiguous run: every admitted function between its first
    # and last claim must be claimed by the same source.
    ordered = [function for function in catalog.functions[image]
               if functions[0].va <= function.va <= functions[-1].va]
    for function in ordered:
        if function.va not in {item.va for item in functions}:
            raise ValueError(
                f"{path}: unit {unit!r} spans {function.symbol} at {function.va:#x} "
                f"without claiming it; split the unit or reconstruct that function"
            )
    for previous, following in zip(functions, functions[1:]):
        if previous.va + previous.size != following.va:
            raise ValueError(
                f"{path}: unit {unit!r}: {previous.symbol} ends at "
                f"{previous.va + previous.size:#x} but {following.symbol} starts at "
                f"{following.va:#x}; the run is not contiguous"
            )
    return tuple(functions)


def _rebind_claims_by_name(
    source: Path,
    image: str,
    claims: tuple[Claim, ...],
    identities: dict[tuple[str, int], str],
) -> tuple[Claim, ...]:
    """Re-address a shared source's ADDRESS() claims through IMAGE's identities."""
    by_name: dict[str, list[int]] = {}
    for (item_image, va), item_name in identities.items():
        if item_image == image:
            by_name.setdefault(item_name, []).append(va)
    rebound: list[Claim] = []
    for claim in claims:
        where = f"{source}:{claim.line}"
        candidates = by_name.get(claim.name, [])
        if len(candidates) != 1:
            raise ValueError(
                f"{where}: {claim.name!r} is not a unique labelled {image} function "
                f"({len(candidates)} identities); name binding needs one"
            )
        rebound.append(replace(claim, va=candidates[0]))
    return tuple(rebound)


def _rebind_data_claims_by_name(
    source: Path,
    image: str,
    claims: tuple[DataClaim, ...],
    identities: dict[tuple[str, int], DataIdentity],
) -> tuple[DataClaim, ...]:
    """Re-address a shared source's DATA() claims through IMAGE's identities."""
    by_name: dict[str, list[int]] = {}
    for (item_image, va), item in identities.items():
        if item_image == image:
            by_name.setdefault(item.name, []).append(va)
    rebound: list[DataClaim] = []
    for claim in claims:
        where = f"{source}:{claim.line}"
        candidates = by_name.get(claim.name, [])
        if len(candidates) != 1:
            raise ValueError(
                f"{where}: {claim.name!r} is not a unique curated {image} datum "
                f"({len(candidates)} identities); name binding needs one"
            )
        rebound.append(replace(claim, va=candidates[0]))
    return tuple(rebound)


def _bind_data_claims(
    unit: str,
    image: str,
    source: Path,
    claims: tuple[DataClaim, ...],
    identities: dict[tuple[str, int], DataIdentity],
    claimed: dict[tuple[str, int], str],
    *,
    data_only: bool = False,
) -> tuple[Datum, ...]:
    """Validate one source's DATA() claims against the curated data identities."""
    data: list[Datum] = []
    for claim in claims:
        where = f"{claim.source or source}:{claim.line}"
        identity = identities.get((image, claim.va))
        if identity is None:
            raise ValueError(
                f"{where}: DATA({claim.va:#x}) is not a curated {image} datum in "
                "data_identities.tsv"
            )
        if claim.name != identity.name:
            raise ValueError(
                f"{where}: DATA({claim.va:#x}) defines {claim.name!r} but the identity "
                f"inventory names it {identity.name!r}"
            )
        if claim.size != identity.size:
            raise ValueError(
                f"{where}: DATA({claim.va:#x}, {claim.size:#x}) disagrees with the curated "
                f"size {identity.size:#x} of {identity.name}"
            )
        if identity.storage not in {"load", "bss"}:
            raise ValueError(
                f"{where}: {identity.name} has storage {identity.storage!r}; only load and "
                "bss data can be claimed"
            )
        # A data-only unit may also claim named read-only data: an object
        # whose only contribution is a few const words (VS.EXE's heap words
        # after the last unit's switch tables). A code unit's read-only data
        # stays its anonymous RODATA()/JUMPTABLES() ranges.
        allowed_sections = {"load": {".data", ".sdata", *((".rodata",) if data_only else ())},
                            "bss": {".bss", ".sbss"}}
        if claim.section not in allowed_sections[identity.storage]:
            raise ValueError(
                f"{where}: {identity.name} claims {claim.section!r}, invalid for "
                f"{identity.storage} storage"
            )
        if identity.section and claim.section != identity.section:
            raise ValueError(
                f"{where}: {identity.name} claims {claim.section!r}, but curated "
                f"section evidence says {identity.section!r}"
            )
        owner = claimed.get((image, claim.va))
        if owner is not None:
            raise ValueError(f"{where}: {identity.name} is already claimed by unit {owner!r}")
        # GCC emits each output section's data in source order, but the
        # sections are independent: a unit may define its .sbss statics before
        # its later .sdata words, as the functions that use them require.
        previous = next((datum for datum in reversed(data)
                         if datum.section_name == claim.section), None)
        if previous is not None and claim.va <= previous.va:
            raise ValueError(
                f"{where}: DATA({claim.va:#x}) does not ascend after {previous.va:#x}; "
                f"a unit's {claim.section} claims follow the linked order"
            )
        claimed[(image, claim.va)] = unit
        data.append(Datum(claim.va, claim.size, identity.name, identity.storage, identity.scope,
                          claim.section, identity.reservation_size))
    return tuple(data)


def _overlaps_other_unit(image: str, va: int, size: int, units: list[Unit]) -> str | None:
    """The unit whose anonymous RODATA/JUMPTABLES/SDATA range meets [va, va+size)."""
    for other in units:
        if other.image == image and any(
            va < start + extent and start < va + size
            for _kind, start, extent in other.owned_ranges()
        ):
            return other.unit
    return None


def _range_claim(source: Path, image: str, kind: str, claims, units: list[Unit],
                 own: tuple[tuple[str, int, int], ...]) -> tuple[int, int] | None:
    """Validate a unit's single RODATA() or JUMPTABLES() range."""
    if not claims:
        return None
    if len(claims) > 1:
        raise ValueError(f"{source}: a unit claims at most one {kind}() range")
    claim = claims[0]
    layout = IMAGE_LAYOUTS[image]
    if claim.size <= 0 or claim.va & 3 or not layout.contains(claim.va, claim.size):
        raise ValueError(
            f"{source}:{claim.line}: {kind}({claim.va:#x}, {claim.size:#x}) must be a "
            f"word-aligned range inside the {image} load image"
        )
    other = _overlaps_other_unit(image, claim.va, claim.size, units)
    if other is not None:
        raise ValueError(f"{source}:{claim.line}: {kind} range overlaps unit {other!r}")
    for owned_kind, start, extent in own:
        if claim.va < start + extent and start < claim.va + claim.size:
            raise ValueError(f"{source}:{claim.line}: {kind} range overlaps the unit's "
                             f"{owned_kind} range")
    return claim.va, claim.size


def _sdata_ranges(
    source: Path,
    image: str,
    profile: Profile,
    claims,
    data_claims: tuple[DataClaim, ...],
    units: list[Unit],
    own: tuple[tuple[str, int, int], ...],
) -> tuple[tuple[int, int], ...]:
    """Validate a unit's SDATA() small-data literal ranges.

    Only a -G compile emits anonymous constants into .sdata, so the claim
    requires a small-data profile. Each range is word-aligned (the compiler
    aligns each constant), lies in the load image, and may not overlap a
    named claim of this unit or another unit's ranges. A unit whose literals
    interleave with its named .sdata claims one range per run, ascending.
    """
    ranges: list[tuple[int, int]] = []
    for claim in claims:
        where = f"{source}:{claim.line}"
        if profile.small_data <= 0:
            raise ValueError(
                f"{where}: SDATA() needs a small-data profile; profile {profile.name!r} "
                "compiles with -G0"
            )
        layout = IMAGE_LAYOUTS[image]
        if claim.size <= 0 or claim.va & 3 or not layout.contains(claim.va, claim.size):
            raise ValueError(
                f"{where}: SDATA({claim.va:#x}, {claim.size:#x}) must be a word-aligned "
                f"range inside the {image} load image"
            )
        end = claim.va + claim.size
        if ranges and claim.va < ranges[-1][0] + ranges[-1][1]:
            raise ValueError(f"{where}: SDATA ranges must ascend without overlapping")
        for owned_kind, start, extent in own:
            if claim.va < start + extent and start < end:
                raise ValueError(f"{where}: SDATA range overlaps the unit's {owned_kind} range")
        for datum in data_claims:
            if datum.va < end and claim.va < datum.va + datum.size:
                raise ValueError(f"{where}: SDATA range overlaps DATA claim {datum.name}")
        other = _overlaps_other_unit(image, claim.va, claim.size, units)
        if other is not None:
            raise ValueError(f"{where}: SDATA range overlaps unit {other!r}")
        ranges.append((claim.va, claim.size))
    return tuple(ranges)


def _check_together_read_only(source: Path, image: str, jumptable_claims) -> None:
    """An image that keeps cc1's read-only order (sdk.keep_read_only_together:
    every FDAT overlay, and a PS-X EXE whose images.toml row says
    `read_only = "together"`) has each unit's constants and switch tables in
    one run, claimed with RODATA() alone."""
    if read_only_mode(image) == "together" and jumptable_claims:
        raise ValueError(f"{source}:{jumptable_claims[0].line}: a {image} unit claims its "
                         "switch tables inside its RODATA() run, not with JUMPTABLES()")


def _check_link_order(path: Path, name: str, image: str, start: int, first: bool,
                      has_functions: bool, units: list[Unit], last: bool = False) -> None:
    """Units are listed in linked order, which ascends by address per image.

    The exception is opt-in: a data-only unit marked `link = "first"` links
    ahead of every code unit of its image, the way an object listed first on
    the PSYLINK command line allocates its .sdata/.sbss/.bss batch before the
    code's (VS.EXE's start-up module reads words of the first .sbss run with
    lui pairs, so an earlier object allocated them). Such units are listed at
    the start of the image's block and ascend among themselves; the units
    after them ascend as usual.

    Its mirror, `link = "last"`, is a data-only unit whose first datum lies
    below the code (read-only data) but whose object follows the last code
    unit: VS.EXE's seven heap words sit after the last unit's switch tables.
    It is listed after every code unit of its image and is not compared by
    address; no code unit may follow it.
    """
    image_units = [unit for unit in units if unit.image == image]
    if last or has_functions:
        if has_functions and any(unit.linked_last for unit in image_units):
            raise ValueError(f"{path}: unit {name!r} claims functions after a unit linked "
                             'last (link = "last")')
        if last:
            if has_functions or first:
                raise ValueError(f"{path}: unit {name!r}: only a data-only unit may be "
                                 'linked last (link = "last")')
            return
    if first:
        if has_functions:
            raise ValueError(f"{path}: unit {name!r} claims functions; only a data-only unit "
                             'may be linked first (link = "first")')
        if any(not unit.linked_first for unit in image_units):
            raise ValueError(f"{path}: unit {name!r} links first and must be listed before "
                             f"the other {image} units")
        previous = image_units[-1] if image_units else None
    else:
        ordinary = [unit for unit in image_units
                    if not unit.linked_first and not unit.linked_last]
        previous = ordinary[-1] if ordinary else None
    if previous is not None and previous.va >= start:
        raise ValueError(
            f"{path}: unit {name!r} at {start:#x} is listed after "
            f"{previous.unit!r} at {previous.va:#x}; units follow the linked order"
        )


def _relative(path: Path) -> str:
    try:
        return path.resolve().relative_to(REPO.resolve()).as_posix()
    except ValueError:
        return str(path)


def _fragment_users(path: Path, rows: list[tuple[str, str, Path]]) -> dict[Path, list[str]]:
    """Map each fragment (resolved) to the units that include it, in manifest order.

    ROWS are (unit, image, source) for the C units whose source exists. A file
    is a unit source or a fragment, never both; a unit includes a fragment
    once; and an image compiles a fragment in at most one of its units (a
    second copy would define its functions and data twice in one program).
    """
    sources = {source.resolve(): name for name, _image, source in rows}
    users: dict[Path, list[str]] = {}
    per_image: dict[tuple[Path, str], list[str]] = {}
    for name, image, source in rows:
        first: dict[Path, str] = {}
        for edge in include_edges(source):
            target = edge.target.resolve()
            where = f"{_relative(edge.includer)}:{edge.line}"
            if target in sources:
                raise ValueError(
                    f"{where}: {_relative(target)} is the source of unit "
                    f"{sources[target]!r} and a fragment of unit {name!r}; a file is "
                    "one or the other")
            if target in first:
                raise ValueError(f"{where}: unit {name!r} includes {_relative(target)} "
                                 f"again (first at {first[target]})")
            first[target] = where
            users.setdefault(target, []).append(name)
            per_image.setdefault((target, image), []).append(name)
    for (target, image), names in per_image.items():
        if len(names) > 1:
            raise ValueError(
                f"{path}: fragment {_relative(target)} is included by {len(names)} {image} "
                f"units ({', '.join(names)}); a fragment has at most one includer per image")
    return users


def _check_wrapper_path(path: Path, name: str, image: str, source: Path, *,
                        require: bool | None = None) -> None:
    """A unit source is named src/units/<image key>/<suffix>.c; a unit still
    waiting for its layout stage keeps src/<image key>/<suffix>.c.

    REQUIRE (default REQUIRE_UNIT_WRAPPERS) applies the rule to every unit;
    otherwise only to sources already under src/units/ (a test manifest
    with sources elsewhere)."""
    if require is None:
        require = REQUIRE_UNIT_WRAPPERS
    key = image_key(image)
    stem = name[len(key) + 1:] if name.startswith(f"{key}.") else name
    expected = f"{UNIT_WRAPPER_ROOT}/{key}/{stem}{source.suffix}"
    pending = name in PENDING_SPLIT_UNITS or image.startswith(PENDING_WRAPPER_IMAGE_PREFIX)
    if pending and source.as_posix() == f"src/{key}/{stem}{source.suffix}":
        return
    if not (require or source.as_posix().startswith(f"{UNIT_WRAPPER_ROOT}/")):
        return
    if source.as_posix() != expected:
        raise ValueError(f"{path}: unit {name!r} source {source.as_posix()} must be {expected}")


def _check_path_lengths(paths: list[str]) -> None:
    limit = _max_source_path()
    if limit is None:
        return
    long = [item for item in paths if len(item) > limit]
    if long:
        raise ValueError(f"source paths longer than the assembler's {limit}-character file "
                         f"name limit: {', '.join(long)}")


def _check_source_tree(unit_sources: set[str], fragments: set[str], root: Path = REPO) -> None:
    """Every src/**/*.c (and *.inc) is a unit source or an included fragment."""
    # Dot files are disposable copies (kf hypotheses) and never units.
    orphans = [path for path in tree_orphans(root, unit_sources, fragments)
               if path not in LEGACY_ORPHANS]
    if orphans:
        raise ValueError(
            f"no unit lists or includes {', '.join(orphans)}; every src/ C file is a "
            "config/units.toml source or a fragment a unit includes")


def load(
    path: Path = UNITS_MANIFEST,
    *,
    config_dir: Path = RETAIL_CONFIG,
    require_sources: bool = True,
    write_bindings_file: bool = False,
    check_tree: bool | None = None,
) -> Manifest:
    """Load and validate the manifest.

    CHECK_TREE (default: when loading the repository's own manifest with its
    sources) also rejects src/ C files that no unit lists or includes.
    """
    if check_tree is None:
        check_tree = require_sources and path.resolve() == UNITS_MANIFEST.resolve()
    try:
        with path.open("rb") as stream:
            data = tomllib.load(stream)
    except FileNotFoundError:
        raise ValueError(f"{path}: missing reconstruction-unit manifest") from None
    if set(data) - {"profiles", "unit"}:
        raise ValueError(f"{path}: unknown top-level keys: {sorted(set(data) - {'profiles', 'unit'})}")
    raw_profiles = data.get("profiles", {})
    if not isinstance(raw_profiles, dict) or not raw_profiles:
        raise ValueError(f"{path}: [profiles] must define at least one profile")
    profiles = {name: _profile(name, row) for name, row in raw_profiles.items()}
    raw_units = data.get("unit", [])
    if not isinstance(raw_units, list):
        raise ValueError(f"{path}: [[unit]] entries must be an array of tables")

    source_users = Counter(Path(str(row.get("source", ""))) for row in raw_units
                           if isinstance(row, dict))
    # Fragments first: a fragment's data rule depends on how many units include it.
    c_rows = []
    for row in raw_units:
        if not isinstance(row, dict):
            continue
        row_source = Path(str(row.get("source", "")))
        if (row_source.suffix.lower() == ".c" and not row_source.is_absolute()
                and ".." not in row_source.parts and (REPO / row_source).is_file()):
            c_rows.append((str(row.get("unit", "")), str(row.get("image", "")).upper(),
                           REPO / row_source))
    fragment_users = _fragment_users(path, c_rows)
    shared_fragments = frozenset(
        fragment for fragment, users in fragment_users.items() if len(users) > 1)
    fragment_paths = {_relative(fragment) for fragment in fragment_users}
    _check_path_lengths(sorted({*(_relative(source) for _name, _image, source in c_rows),
                                *fragment_paths}))
    catalog = load_catalog(config_dir)
    identities = identity_names(config_dir)
    vendored_names = {
        (function.image, function.va): function.symbol
        for image in IMAGE_LAYOUTS
        for function in catalog.functions[image]
        if function.scope == "vendored"
    }
    curated_data = data_identities(config_dir)
    units: list[Unit] = []
    seen_names: set[str] = set()
    claimed: dict[tuple[str, int], str] = {}
    claimed_data: dict[tuple[str, int], str] = {}
    binding_rows: list[dict[str, object]] = []
    for index, row in enumerate(raw_units, 1):
        if not isinstance(row, dict):
            raise ValueError(f"{path}: unit #{index} is not a table")
        required = {"unit", "image", "source", "profile"}
        optional = {"bind", "defines", "scope", "link"}
        missing = required - set(row)
        extra = set(row) - required - optional
        if "va" in extra:
            raise ValueError(
                f"{path}: unit #{index} carries `va`; addresses live only in ADDRESS() claims"
            )
        if missing or extra:
            raise ValueError(
                f"{path}: unit #{index} missing={sorted(missing)} unknown={sorted(extra)}"
            )
        name = str(row["unit"])
        if not UNIT_RE.fullmatch(name):
            raise ValueError(f"{path}: invalid unit id {name!r}")
        if name in seen_names:
            raise ValueError(f"{path}: duplicate unit id {name!r}")
        seen_names.add(name)
        image = str(row["image"]).upper()
        if image not in IMAGE_LAYOUTS:
            raise ValueError(f"{path}: unit {name!r} has unknown image {image!r}")
        profile_name = str(row["profile"])
        if profile_name not in profiles:
            raise ValueError(f"{path}: unit {name!r} references unknown profile {profile_name!r}")
        source = Path(str(row["source"]))
        if source.is_absolute() or ".." in source.parts:
            raise ValueError(f"{path}: unit {name!r} source must be repo-relative")
        source_path = REPO / source
        profile = profiles[profile_name]
        scope = str(row.get("scope", "decomp"))
        if scope not in {"decomp", "vendored"}:
            raise ValueError(
                f"{path}: unit {name!r} scope must be 'decomp' or 'vendored'"
            )
        if source.suffix.lower() not in LANGUAGE_SUFFIXES[profile.language]:
            raise ValueError(
                f"{path}: unit {name!r} source suffix does not match {profile.language}"
            )
        # The layout rule is the repository's; a test manifest is exempt.
        _check_wrapper_path(path, name, image, source,
                            require=REQUIRE_UNIT_WRAPPERS and check_tree)
        if not source_path.is_file():
            if require_sources:
                raise ValueError(f"{path}: unit {name!r} source is missing: {source}")
            continue
        stale = stale_address_names(
            source_path,
            image,
            {**vendored_names, **identities},
            {key: item.name for key, item in curated_data.items()},
        )
        if stale:
            shown = ", ".join(f"{token} -> {name}" for token, name in stale)
            raise ValueError(
                f"{source}: address-derived spellings of labelled identities: {shown}"
            )
        link = str(row.get("link", "address"))
        if link not in {"address", "first", "last"}:
            raise ValueError(f"{path}: unit {name!r} has unknown link mode {link!r}")
        bind = str(row.get("bind", "address"))
        if bind not in {"address", "name"}:
            raise ValueError(f"{path}: unit {name!r} has unknown bind mode {bind!r}")
        raw_defines = row.get("defines", [])
        if not isinstance(raw_defines, list) or not all(
            isinstance(item, str) and DEFINE_RE.fullmatch(item) for item in raw_defines
        ):
            raise ValueError(
                f"{path}: unit {name!r} defines must be a list of preprocessor names "
                "(NAME or NAME=value)"
            )
        defines = tuple(raw_defines)
        claims, data_claims = scan_source(source_path, shared_fragments=shared_fragments)
        rodata_claims = scan_rodata_claims(source_path)
        jumptable_claims = scan_jumptable_claims(source_path)
        sdata_claims = scan_sdata_claims(source_path)
        _check_together_read_only(source, image, jumptable_claims)
        image_token = image_key(image).upper()
        data_claims = tuple(
            claim for claim in data_claims
            if claim.image is None or claim.image == image_token
        )
        if any(claim.image is not None for claim in claims):
            # A shared source spells every image's addresses with ADDRESS_AT();
            # this unit keeps only the claims for its own image. Plain ADDRESS()
            # claims (image None) still default to the unit's image.
            if bind == "name":
                raise ValueError(
                    f"{source}: ADDRESS_AT() claims cannot combine with "
                    'bind = "name"'
                )
            claims = tuple(
                claim for claim in claims
                if claim.image is None or claim.image == image_token
            )
        if bind == "name":
            # A shared source carries the claims of its primary image; another
            # image reuses it by resolving every claimed definition through
            # that image's own identity tables, so the addresses stay
            # image-qualified while the C text is written once.
            # A source only this unit lists may also bind by name: an image's
            # own source that includes a shared fragment (src/maps/common/)
            # whose functions sit at other addresses in other images. Its
            # ranges then belong to that one image.
            if (rodata_claims or jumptable_claims or sdata_claims) and source_users[source] > 1:
                raise ValueError(
                    f"{source}: RODATA()/JUMPTABLES()/SDATA() ranges are image-specific; "
                    f"unit {name!r} cannot bind them by name"
                )
            claims = _rebind_claims_by_name(source, image, claims, identities)
            data_claims = _rebind_data_claims_by_name(source, image, data_claims, curated_data)
        rodata = _range_claim(source, image, "RODATA", rodata_claims, units, ())
        own = (("RODATA", *rodata),) if rodata else ()
        jumptables = _range_claim(source, image, "JUMPTABLES", jumptable_claims, units, own)
        own += (("JUMPTABLES", *jumptables),) if jumptables else ()
        sdata = _sdata_ranges(source, image, profile, sdata_claims, data_claims, units, own)
        if not claims and (not data_claims or own or sdata):
            raise ValueError(
                f"{path}: unit {name!r} needs ADDRESS() claims or DATA() claims "
                f"without RODATA()/JUMPTABLES()/SDATA(): {source}"
            )
        functions = _bind_claims(
            path, name, image, source, claims, catalog, identities, claimed, scope,
        ) if claims else ()
        data = _bind_data_claims(name, image, source, data_claims, curated_data, claimed_data,
                                 data_only=not claims)
        start = functions[0].va if functions else data[0].va
        _check_link_order(path, name, image, start, link == "first", bool(functions), units,
                          last=link == "last")
        units.append(
            Unit(
                name,
                image,
                source.as_posix(),
                profile_name,
                functions,
                data,
                rodata,
                defines,
                scope,
                sdata,
                jumptables,
                link == "first",
                link == "last",
            )
        )
        for ordinal, (claim, function) in enumerate(zip(claims, functions)):
            binding_rows.append({
                "image": image,
                "va": f"{function.va:#x}",
                "kind": "function",
                "name": function.symbol,
                "unit": name,
                "source": (claim.source.resolve().relative_to(REPO).as_posix()
                           if claim.source else source.as_posix()),
                "line": claim.line,
                "ordinal": ordinal,
            })
        for ordinal, (claim, datum) in enumerate(zip(data_claims, data)):
            binding_rows.append({
                "image": image,
                "va": f"{datum.va:#x}",
                "kind": "data",
                "name": datum.symbol,
                "unit": name,
                "source": (claim.source.resolve().relative_to(REPO).as_posix()
                           if claim.source else source.as_posix()),
                "line": claim.line,
                "ordinal": ordinal,
            })
    if check_tree:
        _check_source_tree({source.as_posix() for source in source_users}, fragment_paths)
    if write_bindings_file:
        write_bindings(binding_rows)
    return Manifest(profiles, tuple(units))
