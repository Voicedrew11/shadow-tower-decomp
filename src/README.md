# Reconstructed sources

Every `config/units.toml` unit (one retail object) has its source in `units/<image key>/<unit suffix>.c`: a thin
wrapper with the object's range claims that `#include`s the object's code, or a data-only placement unit that is the
whole object ([units/README.md](units/README.md)). The code lives by program and subsystem, in `.c` fragments the
wrappers include:

- `boot/`: PSX.EXE; `frontend/{movie,title,opening,ending}/`: STR.EXE, TITLE.EXE, OPTXT.EXE, END.EXE;
- `game/<subsystem>/`: ST.EXE (VS.EXE compiles some `anim/` fragments and `gfx/vram.c` too);
- `versus/<subsystem>/`: VS.EXE;
- `maps/NNN_<area>/`: the FDAT overlay NNN of each area, `maps/common/`: the fragments they share
  ([maps/README.md](maps/README.md)).

A new function goes into the fragment that holds its address neighbours, with its `ADDRESS()` claim above it. A file
is a unit source or a fragment, never both, and every `.c` file here is one of them; see
[wrappers and fragments](../docs/build-system.md#wrappers-and-fragments).
