# Units: the placement objects

Every `config/units.toml` unit is one object of the retail link. A unit that
holds code names its sources in the subsystem tree (`src/game/`,
`src/versus/`, `src/maps/`, ...; [src/README.md](../README.md)). The files
here are the 74 units that hold no code, named after their unit:
`st.bss_pad` is `st/bss_pad.c`.

The `bss_`, `sbss_`, `rdata_` and `sdata_` units (and `optxt/state.c`) hold
only `.bss`/`.sbss` definitions, zero words, holes or link bounds. They exist
so that PSYLINK allocates storage where retail has it: each object's
tentative definitions follow the previous object's, in bucket order, so the
definitions are listed in address order and their names happen to ascend in
bucket ([the linking guide](../../docs/executable-linking.md)). Every user
declares them `extern`. They often mix subsystems and cannot be split, so
they stay here whole, as the full source of their unit.

The three data-only units that hold initialized game tables are content, not
placement, and live in the subsystem tree like code
(`st.data_hooks_matrices_xa` is `src/game/core/tables.c`).
