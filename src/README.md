# Reconstructed sources

Every `config/units.toml` unit (one retail object) has its source in `units/<image key>/<unit suffix>.c`: a thin
wrapper with the object's range claims that `#include`s the object's code, or a data-only placement unit that is the
whole object. The code lives by program and subsystem, in `.c` fragments the wrappers include:

- `boot/`: PSX.EXE; `frontend/{movie,title,opening,ending}/`: STR.EXE, TITLE.EXE, OPTXT.EXE, END.EXE;
- `game/<subsystem>/`: ST.EXE (VS.EXE compiles some `anim/` fragments and `gfx/vram.c` too);
- `versus/<subsystem>/`: VS.EXE;
- `maps/common/`: the fragments the FDAT overlays share.

Not moved yet: the split units in `st/` and `vs/` and the overlay units in `fdat_002/` ... `fdat_472/` keep their
old one-file-per-object sources until the next layout stages. A file is a unit source or a fragment, never both; see
[the build system](../docs/build-system.md).
