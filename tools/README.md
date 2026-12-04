# Tools

`gcc257/` holds the trace hooks (`kf-trace.c`, `kf-trace.h`) that the flake
builds into the instrumented GCC 2.5.7 probe (`cc1psx-257-trace`), which
`scripts/kf/gcc_trace.py` drives. The probe is a compiler experiment, not
historical provenance.

`format.py` lays out every `.c` and `.h` under `src/` and `include/`
(`tools/format.py` formats the tree, `tools/format.py PATH...` some files,
`--check` lists files that are not formatted). It is the Shadow Tower Abyss
decomp's formatter (verdite-project/sta-decomp `tools/format.py`, with its
`.clang-format` and `.uncrustify.cfg` at the repository root): a pre-pass
derives line breaks and blank lines from the tokens alone, clang-format
21.1.8 lays out the code and adds braces around single-statement bodies, and
uncrustify adds the blank lines after finished statements and before a
`return`. Both programs come with `nix develop`. Shadow Tower's changes are
listed in the script's docstring: the uncrustify pass is on by default, the
`ADDRESS()`/`DATA()` claims stay on their own lines for `scripts/kf/model.py`,
and the two `effect_update.c` files keep their brace-less bodies (braces
change that function's frame under GCC 2.7.2). C++ that only the modern type
check reads (`kf/lib/bool.h`, `kf/lib/enum.h`) sits between
`/* clang-format off */` and `/* clang-format on */`. Formatting changes no
object: run it, then `kf build` and compare the image hashes.
