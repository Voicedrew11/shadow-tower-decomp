/*
 * FDAT_152.BIN's handler table: the first source of fdat_152.main, which
 * goes on with the 21 functions every overlay starts with
 * (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), the shared creature_pick_move.c,
 * in that order (config/units.toml). One object, because
 * creature_pick_move's switch table is 8-aligned after
 * creature_run_script_command's in the same read-only run.
 * slide_ground_item.c follows as an object of its own.
 */
#include <kf/lib/address.h>
#include <game/core/data.h>
#include <maps/fdat.h>

RODATA(0x801eb560, 0x24c)

const FdatHeader fdat_header = {
    20,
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
            map_object_hook_none,
            map_hook_none,
            map_hook_none,
            (AreaHook)map_use_item_on_object,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            creature_pick_move,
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
    71,
};
