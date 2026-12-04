# Shared declarations

The reconstructed game's headers. The compiler searches this directory, then `vendor/include/`, then the hash-pinned
Runtime Library 4.2 `INCLUDE/` directory (`PSYQ_INCLUDE`, see [the toolchain page](../docs/toolchain.md)). SDK wrappers,
missing API declarations and case-sensitive header shims live in [`vendor/include/`](../vendor/README.md).

The tree mirrors [`src/`](../src/README.md): a header sits under the program and subsystem of the code it declares
(`include/game/cd/` for `src/game/cd/`). Includes are spelled from here with angle brackets:
`#include <game/cd/cd.h>`, `#include <versus/menu/menu.h>`.

```
include/
  kf/lib/        support shared by every program: address.h (ADDRESS/DATA/RODATA claims), types.h, bool.h,
                 enum.h, null.h, offsetof.h, memory_layout.h
  game/          ST.EXE, the game (the FDAT overlays and VS.EXE read these too)
    core/        main and game loop, memory helpers, scratchpad, heap bounds; data.h (the shared globals)
    cd/          CD state and request ring, request kinds, archive numbers
    gfx/         graphics state, TIM placement and upload
    model/       mesh faces, model slot bases, model_load.h (archive member loaders, sound bank slots)
    anim/        animated model files and vertex animation
    world/       vis.h (visibility lists, the three world tables), world_ids.h, world_objects.h, lighting.h
    area/        area loading, hooks.h (the area handler table)
    effect/      effect pool, definitions and kinds
    player/      player state, ids, stats, equipment slots
    item/        item counts and use, item ids
    menu/        menu screens and ids, the pause menu, equip.h (equipment screen), arrange_list.h (id grid)
    ui/          HUD, glyphs and text, number words
    save/        memory card access, save data and snapshots
    sound/       sound functions, sound ids, XA playback
    input/       controller state and buttons
  maps/          the FDAT_nnn.BIN overlays: fdat_header.h (the header and hook table every overlay
                 exports), fdat.h (what the overlays share), fdat_nnn.h (overlay nnn's own functions
                 and the words a later unit of it reads)
  versus/        VS.EXE, versus mode: core/ anim/ cd/ effect/ fighter/ gfx/ menu/ model/ save/ sound/ ui/
  frontend/
    opening/     OPTXT.EXE's state word
```

- **ST headers are shared.** The overlays and VS.EXE use the `game/` headers for ST's record types; the `versus/`
  headers include them and add what VS does differently. Where a VS port of an ST function has another signature,
  the ST prototype sits under `#ifndef VS_EXE`, and every VS unit defines `VS_EXE` (`config/units.toml`).
- **Every header is guarded**, so including it again adds no tokens; the listed files of a joined unit rely on that. Guards
  are `<IMAGE>_<FILE NAME>_H`: `ST_` under `game/` and `maps/`, `VS_` under `versus/`, `OPTXT_` under
  `frontend/`, `KF_` under `kf/lib/`.
- **Private headers end in `_local.h`.** A macro that several files share (of one object, or of two objects
  that each keep a copy of the same code, such as an ST object and its VS port) sits in
  `<area>/<subsystem>/<topic>_local.h` next to that subsystem's public header, for example `game/ui/prim_local.h`
  (`NEW_PRIM`) or `versus/menu/menu_local.h`. It is guarded, holds macros only (so it adds
  no tokens), and its head comment lists the objects and files allowed to include it; each of them includes it
  last in its header list. Nothing else includes a `_local.h` header.
- **Every header compiles on its own; a file includes what it uses.** A header includes the headers its own
  declarations need (Clang compiles each header alone). A source or header lists a header when it spells a name
  that header declares (or a header it brings that the file does not list itself), counting the names in the bodies
  of the macros it uses, or when an SDK header listed after it needs it first: the Psy-Q headers do not include
  `sys/types.h` themselves. A few headers keep a line nothing in them spells because units rely on what it brings.
  `kf layout trim-includes` finds unused lines with Clang; by default it drops only those whose removal leaves every
  including unit's tokens unchanged (`--check` reports only), `--effective` drops every unused line and then needs
  each unit to compile under Clang and the full build gate.
- **Head comments and prototype groups cite the code** they declare: the file (`src/game/cd/cd_file.c`), or the
  object (`st.render`) when a statement covers the whole object.
- **One declaration per function and global.** Each is declared once, in the header of the subsystem whose source
  defines it, grouped under that file's path; the files that use it include that header, and no `.c` file declares
  a function or global of another file. Where VS.EXE or an overlay defines a function of the same name with the
  same type, the one declaration serves both (`game/` for ST/VS twins, `maps/fdat.h` for the handlers several
  overlays define); where the types differ, each program or overlay declares its own (`#ifndef VS_EXE` in the ST
  header, `maps/fdat_nnn.h`). Prototypes carry the types retail's callers pass (promoted `int` where a call
  passes a value unconverted); a definition that takes a narrower type converts a promoted parameter in its body
  (`int archive_arg` -> `u16 archive`) or keeps its old-style form. `.c` files keep only their own static functions'
  forward declarations, and `src/game/sound/xa.c` its non-builtin `memcpy`. Where retail compiled an object
  without a prototype in scope, the header keeps that object's view next to the prototype, selected by a unit
  `defines` switch and explained there (`game/area/area.h`, `game/world/world.h`, `versus/ui/ui.h`).
- `game/core/data.h` and `versus/core/data.h` hold the globals the data placement units (`src/units/`) define and
  several modules share.
- The tooling treats all of `include/` as headers (Boolean, cast and parameter audits, the cleanliness board,
  inventories); none of it depends on the folder names below `include/`.
