# Map overlays

ST.EXE keeps the code that only one area needs out of the resident program. Each area's code is
a small overlay, `FDAT_nnn.BIN`, an entry of the archive `FDAT.T` that ST.EXE reads to
`0x801eb560` (the end of its bss) when the player enters the area. The overlay starts with a
handler table (`FdatHeader`, `include/maps/fdat_header.h`): ST.EXE calls the area's hooks and the
creatures' and objects' handlers through it, so the overlay never needs symbols from the
resident program's side beyond the ones it calls.

Every overlay is linked from one or more retail objects (`config/units.toml`, image
`FDAT_nnn.BIN`): `fdat_nnn.main`, `fdat_nnn.creature_step_script` in 19 overlays and, in a few,
extra objects (`fdat_012.map_step_creature` ...). Their code lives here:

- `common/`: the code every overlay (or a group of them) compiles from the same source: the 21
  creature functions each overlay starts with (`creature_actions.c`, `creature_commands.c`,
  `creature_scenes.c`), the shared map handlers `creature_pick_move.c` and
  `creature_step_script.c`, and the four shops' `map_enter_shop.c`. They carry FDAT_002.BIN's
  addresses; the other overlays bind them by name.
- `NNN_<area>/header.c`: the first source of overlay NNN's main object: its handler table, the
  object's `RODATA()` claim and, in some overlays, state its handlers share. `fdat_nnn.main` lists
  it, the three common creature files, then the area's handlers (`map.c`) and the shared handlers
  among them, in link order: one translation unit, since retail's object cannot be cut (the
  table has no code or data identity of its own, and the switch tables follow the object's
  constants).
- `NNN_<area>/map.c`: the area's own handlers in the main object.
- `NNN_<area>/<what>.c`: an extra object of that overlay, named from its unit
  (`fdat_012.map_step_creature` -> `012_cursed_region/step_creature.c`).

The declarations are in `include/maps/`: `fdat.h` declares the common code and the handlers several
overlays define with one type (`map_restore_progress`, `map_update_events`, ...), each overlay's own;
`fdat_nnn.h` declares overlay nnn's other functions and the words one of its units defines and a
later one reads. The overlay's files include its `fdat_nnn.h`; `header.c` takes the handler table's
entries from these headers.

## Which overlay is which area

`area_load_update` (`game/area/area_load.c`) loads FDAT.T member `request_area * 10 + 2` as the
overlay and then makes the requested area current, so `FDAT_nnn.BIN` belongs to area `nnn / 10`.
`menu_area_info_draw` (`game/menu/menu_draw.c`) shows an area's name as message
`MSG_AREA_NAMES + area` (700 + area) of STAT.T member 0 (`include/game/menu/menu_ids.h`). The folder
name is that message, lower-cased, spaces to underscores, prefixed with the overlay number so the
folders sort like the archive.
STAT.T has an area name for exactly the areas that have an overlay and none for the others,
which cross-checks the relation. The names were read locally from a retail disc; no game text
is stored in this repository beyond the folder names.

The four shop overlays (areas 44-47) have no area name in STAT.T. Their folders are named by
what each shop's `map_run_shop_visit` asks `shop_run` for (`menu->mode`, see `game/menu/shop.c`):
1 a buy list (`442_shop_buy`), 2 and 4 trading an item for a healing potion
(`452_shop_healing_potion`) or a magic potion (`462_shop_magic_potion`), 8 a repair list
(`472_shop_repair`). These four names are provisional: they describe the shop, not what the
game calls it.

Areas 0, 40 and 41 share one area name, the tower's own, and are its three stairwell sections:
they share FDAT.T's stream, image and sound members, have no monsters, items or save point, and
every exit is a transition door into a world area (none joins the three to each other). Their
folders add what each section is for. Area 0 (`002_shadow_tower_start`) is where a new game
starts (`game_load_start_file` reads floor 0, and `player_reset_new_game` puts the default save
point there); its doors lead to the Human and Earth worlds. Area 40
(`402_shadow_tower_fire_water`) has the Earth, Fire and Water doors, plus a door to area 39,
which has no FDAT.T members and no name. Area 41 (`412_shadow_tower_void_gate`) has the doors
from Water to Death and the warp to the Void (area 30). Its `map_restore_progress` removes that
warp once event flag 39 is set, which only the Void's `map_update_events` does, together with
the request for the ending: on a cleared game the warp is gone.

| overlay | area | folder |
|---|---:|---|
| 002 | 0 | `002_shadow_tower_start/` |
| 012 | 1 | `012_cursed_region/` + `step_creature.c`, `use_item.c`, `start_creature_fall.c`, `falling_creature.c`, `approach_trigger.c` |
| 022 | 2 | `022_false_eye_area/` |
| 032 | 3 | `032_phoenix_cave/` |
| 042 | 4 | `042_solitary_region/` + `rising_creature.c` |
| 052 | 5 | `052_hidden_region/` |
| 062 | 6 | `062_forgotten_region/` |
| 082 | 8 | `082_bewilderment_domain/` |
| 092 | 9 | `092_gloomy_domain/` |
| 102 | 10 | `102_impure_pool_area/` |
| 112 | 11 | `112_rotting_cavern/` + `step_creature.c`, `leaving_creature.c` |
| 122 | 12 | `122_quaking_cavern/` + `step_creature.c`, `creature_group.c` |
| 132 | 13 | `132_worship_domain/` |
| 142 | 14 | `142_lingering_curse_layer/` |
| 152 | 15 | `152_false_pit_cavern/` + `step_creature.c`, `slide_ground_item.c` |
| 172 | 17 | `172_screeching_area/` |
| 182 | 18 | `182_ashen_cavern/` + `death_talk.c`, `warp_player.c` |
| 202 | 20 | `202_burning_cavern/` |
| 212 | 21 | `212_sunken_river_area/` |
| 232 | 23 | `232_gate_of_the_dead/` |
| 242 | 24 | `242_molten_cavern/` |
| 252 | 25 | `252_dark_castle_layer/` |
| 262 | 26 | `262_undead_layer/` |
| 272 | 27 | `272_poisonous_cavern/` |
| 282 | 28 | `282_stone_cavern/` + `doors.c` |
| 302 | 30 | `302_void/` |
| 322 | 32 | `322_watery_labyrinth_area/` |
| 332 | 33 | `332_hostile_rock_cavern/` + `step_creature.c`, `kill_open_warp.c` |
| 372 | 37 | `372_white_rain_area/` |
| 382 | 38 | `382_dream_domain/` |
| 402 | 40 | `402_shadow_tower_fire_water/` |
| 412 | 41 | `412_shadow_tower_void_gate/` |
| 442 | 44 | `442_shop_buy/` |
| 452 | 45 | `452_shop_healing_potion/` |
| 462 | 46 | `462_shop_magic_potion/` |
| 472 | 47 | `472_shop_repair/` |
