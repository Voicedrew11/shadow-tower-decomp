# Units: one file per retail object

Each file here is the source of one `config/units.toml` unit, named after it:
`st.render` is `st/render.c`, `fdat_012.map_step_creature` is
`fdat_012/map_step_creature.c` (`kf configure` refuses any other path). A unit
is one object of the retail link, so this tree mirrors the manifest, in its
order, image by image. The code itself lives by program and subsystem under
`src/` ([src/README.md](../README.md)); a unit file only says how that code is
cut into objects.

The objects stay exactly as retail linked them because PSYLINK places data per
object: each object's COMMON requests in symbol-hash bucket order, its own
`.rodata`/`.sdata` runs, its own `-G` setting
([the linking guide](../../docs/executable-linking.md)). Regrouping code across
objects would move data, so the 219 units keep their names and boundaries, and
the subsystem tree is free to group code the way a reader expects.

## Wrappers (145)

A wrapper holds the object's facts and nothing else:

1. a head comment: the image and object and the code it includes; a split
   object's comment also gives its range and the evidence that it is one
   object ("WIP module boundary" when only contiguity says so);
2. the header list the object compiles with;
3. its range claims, `RODATA()`, `JUMPTABLES()` and `SDATA()` (they cover the
   whole object, so they are never in a fragment);
4. head or tail data no single fragment owns (`DATA()`);
5. the `#include`s of its code fragments, in link order.

Most wrappers include one fragment (`st/math.c` includes
`game/math/math.c`). An object that spans several subsystems is split, and its
wrapper lists every piece: `st/render.c` includes 28 fragments, from
`game/gfx/texanim.c` to `game/anim/anim.c`. The head comment names the statics
and macros a later fragment uses from an earlier one, since those only work in
this order.

To read an object, start at its wrapper: the comment says what it is, the
includes are its functions in address order, and `kf try --unit <unit>`
compiles and compares exactly this file.

## Placement units (74)

The `bss_`, `sbss_`, `rdata_` and `sdata_` units (and `optxt/state.c`) hold no
code: only `.bss`/`.sbss` definitions, zero words, holes or link bounds. They
exist so that PSYLINK allocates storage where retail has it: each object's
tentative definitions follow the previous object's, in bucket order, so the
definitions are listed in address order and their names happen to ascend in
bucket. Every user declares them `extern`. They often mix subsystems and
cannot be split, so they stay here whole, as the full source of their unit.

The three data-only units that hold initialized game tables are content, not
placement, and have a wrapper and a fragment like code (`st/data_hooks_matrices_xa.c`
-> `game/core/tables.c`).
