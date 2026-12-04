/*
 * FDAT_172.BIN's handler table and the state its handlers share: the first
 * source of fdat_172.main, which goes on with the 21 functions every overlay
 * starts with (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), in that order
 * (config/units.toml). One object, because the picker's switch table is
 * 8-aligned after creature_run_script_command's in the same read-only run.
 */
#include <kf/lib/address.h>
#include <game/core/data.h>
#include <maps/fdat.h>

RODATA(0x801eb560, 0x24c)

/* 0 until item 298 is used (1), 0xff once its scene ran (flag 26). */
DATA(0x801edfd0, 0x4, ".bss")
static int fdat_801edfd0;
/* Entry 48: 0 asleep, 0xfd hit, 0xfe awake, 0xff gone (flags 29, 30). */
DATA(0x801edfd4, 0x4, ".bss")
static int fdat_801edfd4;
/* 0 until table A entry 33 is beaten, 1 then (flag 27), 0xff once it left. */
DATA(0x801edfd8, 0x4, ".bss")
static int fdat_801edfd8;

const FdatHeader fdat_header = {
    22,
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
            map_talk_on_player_death,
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
    73,
};
