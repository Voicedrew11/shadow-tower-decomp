/*
 * FDAT_232.BIN's handler table: the first source of fdat_232.main, which
 * goes on with the 21 functions every overlay starts with
 * (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), in that order
 * (config/units.toml). One object, because the picker's switch table is
 * 8-aligned after creature_run_script_command's in the same read-only run.
 * creature_step_script.c (compiled with
 * FDAT_PICK_MOVE=map_pick_creature_move, config/units.toml),
 * talk_on_player_death.c follow as objects of their own.
 */
#include <kf/lib/address.h>
#include <maps/fdat.h>

RODATA(0x801eb560, 0x24c)

const FdatHeader fdat_header = {
    28,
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
    79,
};
