/*
 * FDAT_382.BIN's handler table and the state its handlers share: the first
 * source of fdat_382.main, which goes on with the 21 functions every overlay
 * starts with (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), in that order
 * (config/units.toml). One object, because the picker's switch table is
 * 8-aligned after creature_run_script_command's in the same read-only run.
 */
#include <kf/lib/address.h>
#include <maps/fdat.h>

RODATA(0x801eb560, 0x24c)

/* 1 when entries 0..2 and 32 stand (flags 21..23). */
DATA(0x801edafc, 0x4, ".bss")
static int fdat_801edafc;
/* 0xff once the scene ran (record 1's stream counter 2). */
DATA(0x801edb00, 0x4, ".bss")
static int fdat_801edb00;
/* Table A entry 32 beaten: 0, 1 this visit, 0xff gone (flag 24). */
DATA(0x801edb04, 0x4, ".bss")
static int fdat_801edb04;

const FdatHeader fdat_header = {
    43,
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
            map_hook_none,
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
    94,
};
