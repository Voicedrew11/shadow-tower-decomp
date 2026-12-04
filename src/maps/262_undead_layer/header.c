/*
 * FDAT_262.BIN's handler table and the state its handlers share: the first
 * source of fdat_262.main, which goes on with the 21 functions every overlay
 * starts with (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), in that order
 * (config/units.toml). One object, because the picker's switch table is
 * 8-aligned after creature_run_script_command's in the same read-only run.
 */
#include <kf/lib/address.h>
#include <game/core/data.h>
#include <maps/fdat.h>

RODATA(0x801eb560, 0x24c)

/* Entry 48: 0 asleep, 0xfd hit, 0xfe awake, 0xff gone (flags 29, 30). */
DATA(0x801ee370, 0x4, ".bss")
static int fdat_801ee370;
/* 0xff once record 13's stream counter reached 1 (or entry 50 was hit). */
DATA(0x801ee374, 0x4, ".bss")
static int fdat_801ee374;
/* Table A entry 33 sent off: 0 not yet, 0xff done. */
DATA(0x801ee378, 0x4, ".bss")
static int fdat_801ee378;
/* 0xff once table A entry 49 is beaten. */
DATA(0x801ee37c, 0x4, ".bss")
static int fdat_801ee37c;
/* Item 297 on table B entries 22 and 23: 1 due, 0xff done (second
 * flag word bits 10 and 11). */
DATA(0x801ee380, 0x4, ".bss")
static int fdat_801ee380;
DATA(0x801ee384, 0x4, ".bss")
static int fdat_801ee384;

const FdatHeader fdat_header = {
    0x1f,
    {
            map_hook_none,
            map_update_events,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_restore_progress,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            (AreaHook)map_use_item_on_object,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_pick_creature_move,
            map_step_creature,
            {
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
            },
    },
    82,
};
