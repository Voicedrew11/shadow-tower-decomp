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
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/cd/cd.h>
#include <game/anim/anim.h>
#include <game/sound/sound.h>
#include <game/core/data.h>
#include <game/ui/hud.h>
#include <game/sound/xa.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <game/world/lighting.h>
#include <game/menu/menu.h>

RODATA(0x801eb560, 0x24c)

void map_restore_progress();
void map_update_events();
void map_object_hook_none();
void map_use_item_on_object(short id);
void map_step_creature();

const FdatHeader fdat_header = {
    0x14,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_object_hook_none, map_hook_none, map_hook_none,
        (AreaHook)map_use_item_on_object, map_hook_none, map_hook_none, map_hook_none,
        creature_pick_move, map_step_creature,
        {
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none,
        },
    },
    0x47,
};
