# Reconstructed sources

Every `config/units.toml` unit is one retail object. The code lives by program and subsystem, and each unit names the
file that holds its code (`source`), or the ordered files when retail linked several as one object that cannot be cut
(`sources`, compiled as one translation unit; each such unit says why in `config/units.toml`):

- `boot/`: PSX.EXE; `frontend/{movie,title,opening,ending}/`: STR.EXE, TITLE.EXE, OPTXT.EXE, END.EXE;
- `game/<subsystem>/`: ST.EXE (VS.EXE compiles some `anim/` files and `gfx/vram.c` too);
- `versus/<subsystem>/`: VS.EXE;
- `maps/NNN_<area>/`: the FDAT overlay NNN of each area, `maps/common/`: the files they share
  ([maps/README.md](maps/README.md));
- `units/<image key>/`: the units that hold no code, only storage placement ([units/README.md](units/README.md)).

A new function goes into the file that holds its address neighbours, with its `ADDRESS()` claim above it. No file
includes another `.c` file, and every `.c` file here is listed by a unit; see
[unit sources](../docs/build-system.md#unit-sources).
