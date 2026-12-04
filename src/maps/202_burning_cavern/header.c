/*
 * FDAT_202.BIN's handler table and the state its handlers share: the first
 * source of fdat_202.main, which goes on with the 21 functions every overlay
 * starts with (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), the shared creature_pick_move.c,
 * in that order (config/units.toml). One object, because
 * creature_pick_move's switch table is 8-aligned after
 * creature_run_script_command's in the same read-only run.
 * creature_step_script.c follows as an object of its own.
 */
#include <kf/lib/address.h>
#include <maps/fdat.h>
#include <maps/fdat_202.h>

RODATA(0x801eb560, 0x24c)

/* A word no handler touches; it keeps the scene word four bytes off the code. */
DATA(0x801eda04, 0x4, ".bss")
static int fdat_801eda04 __attribute__((unused));

/* 0xff once door 33 of table B is open. */
DATA(0x801eda08, 0x4, ".bss")
static int fdat_801eda08;

const FdatHeader fdat_header = {
    25,
    {
            map_hook_none,
            map_update_switch_objects,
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
            map_hook_none,
            map_hook_none,
            map_hook_none,
            creature_pick_move,
            creature_step_script,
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
    76,
};
