## Objective and authority

- Reconstruct the Shadow Tower (`SLUS-00863`) sources so the pinned PlayStation
  toolchain can emit objects matching the retail programs.
- This repository contains seven independent linked programs: `PSX.EXE`, `STR.EXE`, `ST.EXE`, `TITLE.EXE`, `OPTXT.EXE`, `VS.EXE`, and `END.EXE`
  (the boot loader plus six programs sharing the 0x80011000 load region), and
  36 headerless code overlays `FDAT_nnn.BIN` that `ST.EXE` loads from
  `ST\COM\FDAT.T` at 0x801EB560. Images share load windows, so an address is
  never an identity without its image. `config/images.toml` is the authority.
- The toolchain is Shadow Tower's own (`docs/toolchain.md`): a native rebuild
  of the SN Systems GCC 2.7.2 compiler (`gcc272cdk-native`), the DOS tools
  ASPSX 2.79D, DMPSX 3.0 (rewrites `INLINE_C.H` GTE placeholders in each
  object), PSYLINK 2.73D and CPE2X 1.5 (run in DOSBox-X, no extender
  staged), Sony Runtime Library 4.2 (LIBPAD from 4.2.1),
  the 4.5 kit's `NONE3.OBJ` and Release 2.5 `MALLOC.OBJ`; it rebuilds `PSX.EXE`
  byte-identical. Profile `probe-gcc272cdk-o2-g0` is the default; units whose
  retail code reads small data `$gp`-relative (PSX.EXE `main`, END.EXE) need
  `probe-gcc272cdk-o2-g8`. The analysis tooling comes from the King's Field II
  project; re-prove any inherited assumption against this game's bytes.
- The PS-X EXEs retain linked bytes, not symbols or relocation tables.
  Functions, data, labels, relocations, and TU ownership under `config/retail/`
  are curated working models, not recovered ground truth.
- Correct source structure outranks a transient fuzzy score. Types, widths,
  ownership, control flow, constants, calls, GTE operations, and referents must
  not be distorted to protect a metric.
- Exact means objdiff `100%`. `--loose` is display-only and is never a closure
  or banking criterion.
- The chain reproduces retail bytes; that does not prove these are the
  binaries or flags FromSoftware ran. Profiles stay named probes, and the
  per-unit `-G` value is evidence from the code, not a known build setting.

## Environment and evidence discipline

- Work in `nix develop`; use only toolchain programs supplied by the flake.
- Extract and initialize hash-identical retail files with
  `kf extract --disc PATH.cue && kf init --retail-dir retail` before binary queries.
- Select one image explicitly for every semantic query:
  `kf sema --image psx|str|st|title|optxt|vs|end|fdat_nnn ...`.
- Before editing a function, inspect its retail disassembly/CFG, callers,
  callees, strings, data references, relocation evidence, adjacent functions,
  source history, and current match state.
- Use the evidence tiers literally: `proven` is decoded direct control flow,
  `validated` passed conservative delinker checks, and `candidate` remains a
  hypothesis. `--confirmed-only` is a filter, not a promotion mechanism.
- Raw instructions, immediate values, delay slots, and ordered relocation
  targets decide correctness. A percentage alone does not.
- A Ninja no-op is not verification after source/config changes. Rebuild the
  affected unit, then run the full `kf build` before handoff or commit.

## Matching campaign

- Use the project `matcher` skill for reconstruction. Do not introduce separate
  wall-identification or permutation doctrine until real matching produces a
  repeatable residue corpus.
- Choose a related campaign from confirmed calls, shared data, repeated source
  shape, or evidence-backed adjacency. Address proximity alone does not prove a
  TU, but it can define a pilot band whose ownership remains explicitly WIP.
- Record a final verdict for each function in a campaign.
- Reconstruct semantics first: signature and widths, structure fields, call
  set, constants, CFG, return form, data identity, and delay-slot schedule.
- Compare from the first real divergence after every focused build. Triage in
  this order: referent/relocation, call set, CFG, then directly evidenced type
  and instruction-selection differences. If those agree, record an
  unattributed codegen residue; do not name a register/scheduler wall.
- Compiler-wall taxonomy is a TODO: first match a representative function
  batch, catalogue recurring residues, prove the exact GCC/profile, then read
  the corresponding MIPS optimizer/backend and validate mechanisms with
  controlled probes. MSVC internals and levers do not transfer.
- Treat a lower intermediate score as an experiment, not automatic
  falsification, when an independently evidenced source fact moved code toward
  retail. The final kept source must be humane and must not regress a banked
  function.
- Code lives by program and subsystem in ordinary `.c` files:
  `src/boot/` (PSX), `src/frontend/<program>/` (STR, TITLE, OPTXT, END),
  `src/game/<subsystem>/` (ST), `src/versus/<subsystem>/` (VS) and
  `src/maps/{common,NNN_<area>}/` (FDAT). Headers mirror it under
  `include/{game,versus,maps,frontend}/`. Each `config/units.toml` unit (one
  retail object) names its code: `source = "..."`, one file that is the
  object, or `sources = [...]`, the files of an object retail linked as one
  translation unit and that cannot be cut (kf compiles a generated unity file
  of quoted includes, `build/gen/tu/`; a comment above the `[[unit]]` block
  says why the object stays whole). Units that hold no code, only storage
  placement, are `src/units/<image key>/<unit suffix>.c`
  (`src/units/README.md`).
- No file includes a `.c` (or `.inc`) file: an object that can be cut is
  cut into translation units of its own, linked in retail order; one that
  cannot is a `sources` list. A compile-time switch an object was built with
  is a unit `defines` entry, never a `#define` in one file for another.
- A function is claimed where its body is: `ADDRESS(0xVA, body_size)` (see
  `include/kf/lib/address.h`) above its definition, spelling labelled
  functions and data by their curated identities. Claims ascend through the
  unit's code (a `sources` list in order), and a unit owns the whole
  contiguous run between its first and last claim. A new function goes into
  the file that holds its address neighbours, at its address position.
  Module boundaries stay WIP because contiguity alone does not prove the
  original file boundary.
- Range claims (`RODATA()`, `JUMPTABLES()`, `SDATA()`) cover a whole object
  and live only in its unit's first source; a file several images compile
  spells them per image (`RODATA_AT("ST", va, size)`), and a unit reads only
  its own image's line. A file one unit compiles may define data under plain
  `DATA()`; a file the units of several images compile is shared verbatim
  and owns data only through image-qualified `DATA_AT()` (functions: one
  `ADDRESS_AT()` per image, or plain claims bound by name).
- Name a file for what it holds, by behaviour (`game/cd/cd_request.c`,
  `game/menu/shop_draw.c`), never by address; an extra overlay object is
  `maps/NNN_<area>/<what>.c`. Repo-relative paths stay within ASPSX's
  252-character file-name limit.
- Every `src/**/*.c` is listed by a unit (no orphans); a unit lists a file
  once, and an image compiles a file in at most one unit. `kf configure`
  enforces these and the no-C-include rule.
- Keep a file's header list to what it uses and every header
  self-contained (include/README.md): `kf layout trim-includes` finds
  unused lines (`--effective` also drops token-bearing ones; then compile
  every unit and run the full gate). A macro that
  several files share (of one object, or of two objects that each keep
  a copy of the code, such as an ST object and its VS port) lives in a
  private header,
  `include/<area>/<subsystem>/<topic>_local.h` next to the subsystem's
  public header: guarded, macros only, its head comment lists the objects
  and files allowed to include it, which include it last. A static
  stays in the file that defines it (a global would become COMMON and
  move), so its users stay in one unit.
- Moving code between files or regrouping a `sources` list must not change
  one token: `kf layout snapshot --ref HEAD` before and `kf layout verify`
  after is the fast check, then the full build and image hashes. Cutting an
  object into new units changes the token streams, so the image hashes
  decide. `kf try --function NAME` compiles the unit that holds NAME and
  compares that function alone; `kf clangd` gives every listed file its
  unit's compile context for editors.
- `config/units.toml` lists units in linked (ascending address) order per
  image and carries no addresses; a function's address lives only in its
  claim.
- A unit's constant pool (string literals, initializers) is its
  `RODATA(va, size)` claim and its switch tables are its
  `JUMPTABLES(va, size)` claim (one of each per unit; retail follows each
  object's constants with its own tables, object by object, so a
  `read_only = "together"` image claims both in one `RODATA()` run):
  jump-table pointer rows and literal strings inside those
  ranges are not separate identities, and the source spells the literals the
  original used.
- A global lives in the module that owns it, defined under
  `DATA(0xVA, size)` with its curated identity name; every other unit declares
  it `extern`. Load-image data is explicitly initialized in source, and the data
  claims of each section ascend inside a source like function claims.

## Game code versus vendored code

- Do not reconstruct Sony/Psy-Q, GNU runtime, or other vendored library bodies
  as game progress. Identify them in `functions_vendored.tsv` with reproducible
  archive/header/signature evidence and exclude them from the denominator.
- Dense COP2/GTE wrapper families, libc-shaped routines, SDK callbacks, and
  startup glue are library candidates even when the current FID census missed
  them. Check the supplied Psy-Q archives and headers before writing source.
- Game functions are reconstructed as C unless retail/source evidence proves a
  hand-written assembly owner. Never use assembly merely to bank instruction
  bytes.
- SDK macros or inline GTE forms may legitimately emit raw COP2 instructions;
  prove the header/macro identity and version rather than hand-transcribing
  `.word` instructions into game source.

## MIPS-I and PlayStation rules

- Every branch, jump, call, and return owns the following instruction as a
  delay slot. The instruction after `jr $ra` is part of the function.
- A GPR load has a one-instruction load delay on the R3000A. Preserve the
  source dependency/scheduling facts that explain intervening instructions.
- `j` and `jal` encode absolute targets within the current 256 MiB region.
  Internal jumps can still require `R_MIPS_26` in a relocatable object.
- `lui` plus a signed low instruction uses carry-adjusted HI16/LO16 semantics;
  `lui` plus `ori` is not interchangeable. Audit the exact low opcode and
  target addend.
- `jalr` and non-return `jr` are unresolved indirect control flow until a table
  or value chain is proved. Do not invent a callee from proximity. The
  known-reference closure gate exempts indirect sites inside vendored Sony
  (Psy-Q) functions by project decision, listing each as a
  `vendored-indirect` witness row; game-code sites still need a proof.
- Signedness and width are first-class codegen facts. Propagate `char`, `u8`,
  `s16`, `u16`, `int`, and pointer types through callers and callees; `lb/lbu`,
  `lh/lhu`, extension instructions, comparisons, and stack argument slots are
  direct evidence.
- O32 passes the first four arguments in `$a0`-`$a3`, later arguments on the
  caller stack, and integer results in `$v0`/`$v1`. Do not infer a signature
  only from one body; inspect its call sites.
- Stack frames, saved `$ra`, and saved `$sN` registers are useful but not
  universal function markers. Leaf functions, tail calls, callbacks, and SDK
  assembly can omit conventional prologues.

## Source modeling

- Recover a literal's meaning and origin, not merely a name for its value.
  For an address-like literal, identify the image, referenced object or memory
  boundary, all consumers, owning module or SDK component, and the definition
  or build mechanism that would maintain it. Distinguish fixed hardware and
  memory-policy constants from object addresses, linker symbols, generated
  constants, and derived expressions. Linked bytes and a 100% match alone do
  not prove how the original source spelled or obtained the value; preserve
  that uncertainty and never compensate by placing individual globals in the
  build system.
- Prefer fixed-width project types at binary boundaries and use typed structs
  once a complete-object extent/field family is supported. Add static layout
  checks for proven sizes and offsets.
- Temporary byte-array views may be used only while ownership is genuinely
  unknown; do not let raw offset arithmetic become the final model for a known
  object.
- Give semantic names only when evidence supports them. Address-derived names
  remain acceptable WIP identities in the inventories and first-pass source;
  do not replace them with invented lore.
- Do not create overlapping globals for interior addresses. Refine the owning
  datum/table/structure instead.
- Preserve authentic library/API types at SDK boundaries. Do not hand-roll an
  incompatible replacement merely because its size matches.
- Keep declarations shared when several functions operate on one object
  family. Do not create incompatible per-file structure views to improve one
  function.
- Fake locals (extra temporaries introduced to steer allocation or
  scheduling) and dead or repeated statements are accepted matching devices
  once semantics agree; original code produced them through macros and
  ordinary mistakes. An unused local that reproduces retail's frame (an
  untouched stack slot) is accepted too: original source often kept them.
  Never add volatile carriers, forced calls, or inline assembly solely to
  steer code generation.

## Relocations, data, and generated inventories

- `config/retail/{functions,data,relocs}.tsv` are manually curated WIP inputs.
  Seed/audit outputs under `build/` are proposals, never automatic truth.
- Source-level function names/signatures and global/static identities live in
  `function_identities.tsv` and `data_identities.tsv`; the delinker names
  target symbols from them, so a source must use the identity spelling.
  Preserve address-derived unresolved names until asm, xrefs, calls, strings,
  or headers support a semantic replacement; methods use `owner_action`.
- Run `kf inventory propose` for MIPS/xref dossiers and `kf inventory ghidra`
  for decompiler candidates. Neither generated report may overwrite a curated
  identity TSV.
- The safe delinker and semantic navigator share validation rules in
  `scripts/kf/relocations.py`. If retail evidence disproves the contract, fix
  the shared rule and add an integration control.
- Candidate relocation absence can prevent an otherwise correct source object
  from reaching exact. Diagnose and curate the relocation/data owner; do not
  remove the real source reference to accommodate an incomplete target object.
- BSS, overlay RAM, pointer tables, and GP-relative data require explicit
  ownership work. Do not infer initialized storage from aggregate objdiff data.
  A `$gp`-relative access is a `mips_gprel16` row decoded against the image's
  `gp` in `config/images.toml` (an FDAT overlay uses `ST.EXE`'s).
- `kf check` gates known-reference closure and target relink only for images
  that at least one source unit claims; for the others,
  `kf verify reachability --image KEY` is the curation worklist.
- Generated build products, reports, and local retail paths are not committed.

## Verification and change discipline

- Preserve user and concurrent changes. Stage only the current campaign.
- Keep source comments operational: ABI constraints, delay-slot-sensitive
  behavior, unresolved identity markers, and concise safety explanations. Do
  not keep score diaries or reconstruction history in C files.
- Keep reusable compiler/MIPS evidence concise in existing technical
  documentation or curated inventories; avoid per-campaign Markdown diaries.
- Every `.c` and `.h` under `src/` and `include/` is laid out by
  `tools/format.py` (tools/README.md); nothing is formatted by hand.
- Before commit: inspect raw constants and referents, run focused matches,
  `tools/format.py` on the files you touched (`--check` lists unformatted
  files), `ruff check scripts tests`, the repository tests, `git diff
  --check`, and a full `kf build`. Run `nix flake check -L` for tooling/flake changes.
- Bank only verified 100% results with `kf bank`; never bank generated or
  unrelated dirty inputs.
- Prefer focused commits such as `match: reconstruct ST math leaf family` or
  `tools: classify MIPS relocation walls`.
