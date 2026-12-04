# Build and progress system

> The build and progress tooling comes from the King's Field II (`SLPS-00069`)
> project. Its toolchain and link model are Shadow Tower's own (see
> [the toolchain page](toolchain.md)); examples that name King's Field
> programs are kept where they illustrate a mechanism.

`kf build` is the source-to-EXE build: the gcc-2.7.2-cdk compiler emits
assembly, ASPSX 2.79D emits native Psy-Q objects, DMPSX 3.0 rewrites the GTE
placeholder words of `INLINE_C.H` in them, PSYLINK 2.73D links those
objects with the Runtime Library 4.2 inputs, and CPE2X 1.5 writes each
executable. See [the linking guide](executable-linking.md) for outputs and
provenance.
It does not read retail executable bytes, calculate match scores, or update
the README. Tool failures stop the build; reconstruction checks are separate.

At the command level, the build is a compiler, an assembler, and a linker:

```text
source files -> compiler -> assembler -> DMPSX -> object files
object files + SDK objects/libraries -> linker -> executable
```

The SDK linker writes an intermediate CPE file; its CPE2X utility wraps that
result in the PlayStation EXE format. The small linker command file lists the
inputs and their order, the executable load origin and entry point, and the
uninitialized sections. PSYLINK chooses individual symbol addresses and applies
relocations. `ADDRESS()` and `DATA()` annotations do not control placement.

The build uses ASPSX's native objects, after DMPSX, for PSYLINK; the
comparison tools translate that same format to ELF only because objdiff
needs it. Every assembled object goes through DMPSX (`rewrite_gte` in
`scripts/psxbuild/sdk.py`; DMPSX 3.0 is given only the object's `.text` code,
see [the toolchain page](toolchain.md#dmpsx)), and the result is checked
against ASPSX's object: one without GTE placeholders must come back
byte-identical, and in one with them only those `.text` words may change,
each into a COP2 command. No maspsx or GNU assembler output enters either
path.

`kf analyze` drives the incremental Ninja graph for inspection. Source
compilation uses the same native SDK path; ELF objects are read-only views
of its LNK outputs. Retail delinking and the progress ledger are comparison
tools and supply no bytes or layout to the executable build. It runs Ninja
with `-k 0`, so a failing image does not stop the others from being checked;
it exits non-zero and lists every failed (or blocked) edge.

## Unit manifest and ADDRESS() claims

`config/units.toml` is the only source-enrolment mechanism. A unit has a stable
ID, an image from `config/images.toml`, its code (one `source` file, or an ordered `sources` list when retail linked
several files as one object; see [unit sources](#unit-sources)), and a named complete
profile. It carries no address: every function a source reconstructs claims
its retail address in the source itself, directly above the definition,

```c
#include <kf/lib/address.h>

ADDRESS(0x8001499c, 0x38)
void game_shutdown(void)
```

`ADDRESS()` expands to nothing; `scripts/kf/model.py` reads the claims and the
manifest loader binds them (`build/gen/bindings.tsv` records the result). The
binding rules are structural, in the spirit of Gruntz's `RVA()`:

- a normal claim must name an admitted, non-vendored, non-fragmented function
  of the unit's image, spelled exactly as `function_identities.tsv` names it,
  so a labelled function is never called by an address-derived name in source,
  and its size must equal the admitted retail body size, so the claim and the
  census cannot drift apart silently;
- a unit explicitly marked `scope = "vendored"` may claim only provider-owned
  functions. It remains in objdiff as a strict source-verification unit, but
  every function must stay exactly 100% and none enters progress or banking;
- claims ascend by address through the unit's code as cpp reads it (a
  joined unit's listed files in order), and a unit owns every admitted
  function between its first and last claim, so a unit is a contiguous
  run of the linked image (address-order incrementalism);
- units are listed in ascending address order within each image, so the
  manifest itself reads as the recovered link order; a data-only unit may
  opt out with `link = "first"`: it is listed at the start of its image's
  block and links before the code units (the object that allocated VS.EXE's
  first .sbss run preceded the start-up module, which reads part of that run
  with lui pairs); its mirror `link = "last"` lists a data-only unit whose
  first datum lies below the code after every code unit, unsorted (VS.EXE's
  heap words follow the last unit's switch tables); and
- an address is claimed by at most one unit.

A unit may also claim its read-only contributions, each once:

```c
RODATA(0x8001235c, 0x178)
JUMPTABLES(0x80011490, 0x18)
```

The compiler writes a unit's constants (string literals, aggregate
initializers, const data) and its switch jump tables to `.rdata`. In the
default (`separate`) read-only mode of a PS-X EXE, every unit's constants
link before any unit's tables, each group in link order, with the SDK
libraries' read-only data after the tables (`STR.EXE`'s pool, then its one
table); the build therefore moves each constant block to `.rodata`
(`separate_read_only` in `scripts/psxbuild/sdk.py`) and the link script
places `.rodata` before `.rdata`. A unit's constant pool ends on an eight-byte
boundary (its zero tail is part of the claim). `RODATA()` claims the
constants, `JUMPTABLES()` the tables; each is a contiguous slice of the image.
The delinker carves them into the module object's `.rodata` and `.rdata`,
rewrites entries that point into the unit's own code into `.text`-relative
words, and resolves the code's references to section offsets, so objdiff
compares tables and literals too. Source literals must therefore appear in
retail order, which the address-ordered functions give for free; a string
that lives inside the range is spelled as the literal the original used, not
as a named extern.

An FDAT overlay unit is the exception: its read-only data stays in cc1 order
under one section (`keep_read_only_together`, selected by
`retail.read_only_mode` for every overlay image, and for a PS-X EXE whose
`config/images.toml` row sets `read_only = "together"`), without the pool padding,
and its single `RODATA()` claim covers constants and switch tables together
(see [the linking guide](executable-linking.md#fdat-overlays) for the retail
evidence). Pointers in that run into the unit's own code are rewritten like
jump-table rows; a pointer into another unit's code needs a reviewed
`mips32_candidate` relocation row.

A unit compiled with a small-data profile (`small_data = 8`) may also claim
its anonymous `.sdata` constants, one ascending range per run between its
named small data:

```c
SDATA(0x8006d6a4, 0xb)
```

GCC's MIPS `SELECT_SECTION` (2.5.7 and 2.7.2 alike) sends every constant of at most `-G` bytes
to `.sdata`, so a short literal (or a local `char buf[2] = " "` initializer)
is an `.sdata` member, while the same text initializing a larger array keeps
the array's type and stays in `.rdata`. ASPSX 2.79 addresses such data with
one `$gp`-relative instruction (native patch type 100, `R_MIPS_GPREL16` in the
ELF view), so `-G8` changes code as well as placement. The delinker packs the
claimed ranges among the unit's `.sdata` `DATA()` claims in address order and
resolves code references to them as `.sdata` offsets; a range never becomes a
symbol. Small statics land in `.sbss` and resolve through that section symbol;
declare their request in `data_reservations.tsv`. `PSX.EXE`'s `main` is the
first `-G8` unit: its program index and three byte pointers are the
`.sdata` run at `0x80010394`, the address `SNMAIN` loads into `$gp`.

A unit with several claims is a module: a translation-unit hypothesis whose
target object is the whole run carved as one section. Address proximity alone
does not prove the original file boundary, so module names stay WIP (a class
name, with an address suffix while a class is split by unreconstructed gaps)
and modules merge as gaps are filled.

### DATA() claims

A module owns a global by defining it under a `DATA()` claim; every other unit
declares the same global `extern`:

```c
DATA(0x80057b0c, 0x4)
static u32 frame_pacer_vsync_count = 0;
```

The claim binds the declarator to the `data_identities.tsv` row at that
address: the name and size must match, the storage must be `load` or `bss`, a
datum is claimed by one unit only, and the claims of each section ascend
inside a source (GCC writes a section's data in source order; a unit's
`.sbss` statics may precede its later `.sdata` words).
Data need not be contiguous with the unit's code. The bindings file records
data claims with `kind=data`. A data-only unit (no `ADDRESS()` claims) may
also claim named `const` data in `.rodata`, carved into its object's
`.rodata` like `.data` claims (VS.EXE's heap words); a code unit's read-only
data stays its anonymous `RODATA()`/`JUMPTABLES()` ranges. A word that
holds a linker-defined bound is relocated against a curated link label
(`link_labels.tsv`, such as PSYLINK's `_bss_org`): its reviewed
`mips32_candidate` row names the label and has the word's value as its
target: the label's address, or that address plus a constant
(`_bss_orgend + 0x84`), whose distance from the label becomes the
relocation addend. The data gate keeps the section `unresolved-link-label` until the
current link's `.SYM` puts the name there.

The delinker carves claimed `load` data from the retail image into the module
object's `.data` section (claims packed in order, each at the alignment its
retail address implies) and claimed `bss` data as `.bss` sizes, with
`STT_OBJECT` symbols whose binding follows the identity's `scope` (`static`
becomes a local symbol). Relocation candidates sited inside claimed data go
through the shared validator; under the safe policy the raw pointer words of
tables remain withheld (`data:` reasons in `relocations_withheld.tsv`), so a
pointer table compares by bytes only until its rows are reviewed.

On the compiled side, the native assembler preserves initialized storage,
private BSS, and exported COMMON requests as distinct records. The ELF reader
preserves those classes: COMMON remains `SHN_COMMON` with its native requested
extent and has no assigned section offset. An equal request does not establish
its final address; only PSYLINK supplies executable placement.

Native section-relative relocations can also change an objdiff score without
changing resolved instructions. For example, in the SLPS-00017 project
`player_warp_to_floor_entry` scored 99.876540%: ASPSX records `.data + 14` where the earlier ELF
path retained `floor_entry_cells - 2`. The table begins at `.data + 16`, so
the expressions agree. An independent comparison resolves all 81 words,
six calls and thirteen address references identically to retail. This does
not waive the strict 100% banking rule or justify changing the source to
influence the inspector's symbol choice.

Private names and function records come from SDK debug metadata. Claimed C
object sizes are measured with the same target compiler and ASPSX in an
auxiliary sizeof query. That query supplies inspection metadata only: neither
its table nor `DATA()` expectations alter the actual native object. The reader
never appends `.size`, `.type`, or allocation directives to game assembly.

### Unit sources

A unit is the retail object; the code is arranged for readers. A unit names
its code in `config/units.toml`: `source = "src/game/cd/cd_file.c"` when the
object is one file, or an ordered `sources = [...]` list when retail linked
the code of several files as one object that cannot be cut (each such unit
says why in a comment above its `[[unit]]` block). The build compiles a list
as one translation unit: kf writes a unity file,
`build/gen/tu/<image key>/<unit suffix>.c`, whose only lines are quoted
`#include`s of the listed files in order, and that generated file is the
unit's compiled source for every tool (`Unit.source`; CMake's unity builds
work the same way). Units that hold no code, only storage placement, keep
their whole source under `src/units/<image key>/`
([src/units/README.md](../src/units/README.md)).

Every source is an ordinary `.c` file under `src/boot`, `src/frontend`,
`src/game`, `src/versus`, `src/maps` or `src/units`, with its own `#include`s
of the headers it uses (each guarded or macro-only, so in a joined unit a
later file's header lines add no tokens). No file includes C text. A macro
shared by several files (of one object, or of an ST object and its VS port)
lives in a guarded, macro-only private header next to the subsystem's public
one (`include/game/ui/prim_local.h`; see
[include/README.md](../include/README.md)). A file lists only the headers it
uses, and every header compiles alone. `kf layout trim-includes` drops a
file's header lines that Clang finds unused and whose removal leaves every
compiling unit's tokens unchanged; `--effective` also drops lines that bring
declarations, after which every unit must compile and the image hashes hold.

The manifest loader enforces the shape:

- no file under `src/` includes a `.c` or `.inc` file;
- a unit lists a file once, and an image compiles a file in at most one of
  its units (a second copy would define it twice in one program);
- every `src/**/*.c` is listed by some unit (an orphan fails `kf configure`);
- `RODATA()`, `JUMPTABLES()` and `SDATA()` describe the whole object and sit
  in the unit's first listed source; a file several images compile spells
  them per image (`RODATA_AT("ST", ...)`), and a unit reads only its own
  image's line;
- a file that one unit compiles may claim data with plain `DATA()`, as its
  definitions compile once; a file compiled by units of several images owns
  data only through image-qualified `DATA_AT()`;
- repo-relative source paths stay within ASPSX's 252-character file-name
  limit ([the toolchain page](toolchain.md)).

Moving code between files, or regrouping a unit's list, must leave the
preprocessed token stream of every unit unchanged (line markers aside, which
only reach debug records), unless the objects themselves change, which the
image hashes then decide. `kf layout snapshot --ref HEAD` stores each unit's
normalized tokens under `build/layout/snapshot` and `kf layout verify`
reports the first differing token per unit and where it now comes from; it is
the fast check before the full build and the image hashes. `kf try --function
NAME` finds the unit and file that hold NAME (`build/gen/bindings.tsv`) and
compares that function alone; `kf hypotheses` edits disposable copies of the
file that holds the function. `kf clangd` writes one `compile_commands.json`
entry per unit source and per listed file of a joined unit, the latter with
its unit's flags and an `-include` of the unit text that precedes it
(`build/clangd/prefix/`), so an editor sees the context the compiler sees.

## Incremental graph

`kf configure` writes `build/build.ninja`. Each image has `base-IMAGE`,
`target-IMAGE`, `compare-IMAGE`, `verify-IMAGE`, and `all-IMAGE` aliases.
Compilation and delinking keep separate image outputs. Comparison synchronizes
every image into `build/objdiff/objdiff.json` and one native `report.json`;
`--image` scopes verification and status to the selected image. Objdiff names
each unit `<image key>/<unit suffix>` (`st/render`) after its `units.toml`
ID, while inventories, relocations, and progress
identities remain keyed by image.

The graph tracks retail executables, curated TSVs, source files, transitive
repo-local headers, manifest profiles, analysis scripts, and a
generated toolchain identity. The delink edge also depends on the manifest,
the unit sources (every listed file of a joined unit), because module target
objects are carved from their claims. Target objects, reconstruction objects, TSVs, projects,
and empty reports are written only when content changes. Removing a unit
prunes its orphan base object at configure time.

The graph's own inputs (scanned sources and headers, scripts and inventories)
are listed in `build/build.ninja.d`, the generator edge's depfile, so editing
any of them regenerates the graph. Ninja cannot regenerate past a deleted file
that a compile or delink edge still names, so `kf analyze`/`kf match` first
reconfigure whenever a depfile entry no longer exists (or the depfile is
absent, as in graphs written before it).

## Status and banking

The status universe is every contiguous, non-vendored function: currently
the admitted rows of `config/retail/functions.tsv` (`kf status` prints them). Progress is counted per function even
when several functions share a module unit; the objdiff report lists each
function inside its unit. Only manifested units with real base objects enter
objdiff. This keeps an absent reconstruction distinct from a
real 0% comparison and prevents zero-total dummy objects from reporting 100%.

The committed `config/match_baseline.tsv` is keyed by `(image, va)`. Its input
fingerprint includes source, transitive local headers, the complete profile,
and toolchain identity. An unchanged fingerprint below its best score is a
regression. A changed fingerprint is reported separately; `--strict` also
gates it against the historical best. A banked identity that disappears from
the report is a loss.

Each compiled base object records that fingerprint beside it
(`<object>.inputs`). When a unit's current fingerprint differs, or the report
is older than its objects, `kf status` starts with a `STALE:` line, marks the
image row `STALE`, and warns which units changed: the numbers shown are the
last analysis, not the current sources. `kf check` and `kf bank` treat the
same condition as a failure.

Only `kf bank` mutates the ledger. It refuses stale reports and dirty build
inputs unless `--dirty` is explicit. `kf bank --unit ID` (or
`--function IMAGE:VA`) updates only the selected unit or function, requires
every selected function to be exactly 100%, and preserves all unrelated
baseline rows; a selector that matches nothing is an error. A bare `kf bank`
rewrites the ledger from the current scores, so it refuses, leaving the ledger
and README untouched, when no function has a score (no build or report) or
when a banked function still in the manifest has none (its unit was not built
or analyzed). A script whose selection list comes out empty runs that bare
bank, so it hits the same refusal instead of emptying the ledger. A banked
function removed from the manifest is still dropped by a bare bank. Normal
builds never update committed progress automatically.

## Generated README status

The compact status block at the top of `README.md` is derived state, not
hand-written documentation. `scripts/kf/readme.py` renders it from the same
strict-100% snapshot as `kf status` and replaces only the text between
`<!-- match-score:start -->` and `<!-- match-score:end -->`.

`kf check` refreshes the block, and `kf analyze` ends in that check. The check
also requires every vendored source-verification function to remain 100% and
compares every owned `.data`, `.rodata`, `.rdata`, and `.bss` contribution against the
retail-delinked object by default. It fails on any byte, exact object-section
extent (including assembler-owned writable/switch-table zero tails materialized
by the delinker),
relocation type/referent, ownership, or comparison-artifact mismatch. `kf bank` also
refreshes it after updating the manual ledger. Concurrent per-image checks
serialize snapshot and replacement through `build/gen/readme.lock`; content is
written atomically and only when it changes. README generation never changes
`config/match_baseline.tsv`.

## Shared sources across images

Shadow Tower's FDAT overlays repeat a common set of functions in every entry,
and VS.EXE carries copies of some ST.EXE code. Shared code is written once,
as an ordinary `.c` file, and every image that links it compiles it at its
place in that image's contiguous run, from at most one unit per image: as a
unit's whole `source`, or as one entry of a unit's `sources` list. There are
two ways to give its functions their per-image addresses.

**Image-qualified claims.** Each definition stacks one claim per image,
`ADDRESS_AT("ST", ...)` then `ADDRESS_AT("VS", ...)`, and data uses
`DATA_AT()` the same way; a range claim of a shared file is spelled per image
too (`RODATA_AT("ST", ...)`), and each unit reads only its own image's line.
VS.EXE's copies of ST.EXE's animation node-list and VRAM helpers work like
this: seven `src/game/anim/` files, which ST.EXE compiles as objects of their
own (`st.anim_list`, `st.vertices`, ...) and VS.EXE as objects of its own or
listed in `vs.anim_set`, and `src/game/gfx/vram.c` (`st.vram`; listed in
`vs.effect_spawn_run`). The
run must be contiguous and in the same order in every image, and its text is
shared verbatim, so every name it spells must be the same identity in both
images. VS copies whose callees or globals carry address-derived
(image-specific) names, or whose structures have VS layouts, stay separate
code under `src/versus/`.

**Binding by name.** The shared file carries the plain `ADDRESS()` claims
of its first image, and the other images' units set `bind = "name"`:

```toml
[[unit]]
unit = "fdat_142.creature_step_script"
image = "FDAT_142.BIN"
source = "src/maps/common/creature_step_script.c"
profile = "probe-gcc272cdk-o2-g0"
defines = ["FDAT_PICK_MOVE=map_pick_creature_move"]
bind = "name"
```

- `bind = "name"` resolves every `ADDRESS()` and `DATA()` claim through the
  unit image's own `function_identities.tsv` / `data_identities.tsv` rows by
  the definition name, so addresses stay image-qualified. The claimed size
  must still equal that image's body size; a size mismatch means the images
  do not share the body and the difference has to be expressed in source.
  A unit's `RODATA()`, `JUMPTABLES()` and `SDATA()` ranges (in its first
  source) belong to its one image and are not name-bound.
- `defines` adds `-DNAME` (or `-DNAME=value`) to the preprocessor run for
  that unit only. Use it for constants that provably differ between the
  images, not to fork whole bodies silently, and for a switch a retail
  object was compiled with (`st.objects` and `st.player_warp` define
  `ST_AREA_REQUEST_LOAD_OLD_STYLE`: retail compiled them without that
  function's prototype in scope, and the one header that declares it keeps
  their view next to the prototype); a file never defines a macro for
  another file to read. Every `VS.EXE` unit defines
  `VS_EXE`: VS reads the ST headers (`include/game/`) for their types, and a
  VS port of an ST function shares its name, so where the port's signature
  differs the ST header hides the ST prototype with `#ifndef VS_EXE`.

The FDAT overlays bind by name, with `FDAT_002.BIN`'s addresses in the
shared files ([src/maps/README.md](../src/maps/README.md)). The 21 functions
every overlay starts with sit at different addresses in seven of the 36
overlays and carry one identity name in all of them; they are the
`src/maps/common/` files `creature_actions.c` (the first ten),
`creature_commands.c` (`creature_run_script_command` and
`creature_choose_action`) and `creature_scenes.c` (the last nine). Each
overlay's main object, `fdat_nnn.main`, is a joined unit: its first source,
`src/maps/NNN_<area>/header.c`, holds the handler table and the one
`RODATA()` run that covers it and `creature_run_script_command`'s switch
table; then come those three common files and, in link order, the area's
own handlers (`map.c`) and the shared handlers that fall among them. The
object cannot be cut: a handler table has no code and no data
identity of its own, the switch tables follow the object's constants, and
nine overlays (and the four shops) start with state their later handlers
use.

Handlers that several overlays share are files named after the function.
`creature_pick_move.c` (23 overlays) is listed where it falls in each
overlay's main object; its switch table is the last entry of the overlay's
read-only run, inside the main object's `RODATA()` claim.
`creature_step_script.c` (19 overlays) is an object of its own,
`fdat_nnn.creature_step_script`, and calls the overlay's move picker: the
shared `creature_pick_move` in 15 of them and an overlay's own variant in
four, which the unit names with `defines = ["FDAT_PICK_MOVE=..."]`.
`map_enter_shop.c` is the first own handler of the four shop overlays. An
overlay's extra objects, `fdat_nnn.map_<what>` (for example
`fdat_012.map_step_creature`), hold more of its own handlers, each a
contiguous run, in `src/maps/NNN_<area>/<what>.c`.

An overlay's handlers keep their state in words right after its code (in
the archive entry's zero tail). They are `.bss` `DATA()` claims of the
first map unit that uses them, with FDAT data identities (`fdat_<address>`).
A unit's single word is a global (a COMMON request placed at its claim) so
that later units of the overlay can declare it `extern`; two or more words
in one unit are statics with `fixed` rows in `data_reservations.tsv`, since
ASPSX packs `.lcomm` requests without alignment and retail keeps them in
consecutive words. A map handler's own read-only data, such as
`FDAT_032.BIN`'s `RECT` initializer, is a `RODATA()` claim of its unit for
that slice of the overlay's read-only run.
