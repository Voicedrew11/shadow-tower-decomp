/*
 * FDAT_102.BIN's handler table and the state its handlers share: the first
 * source of fdat_102.main, which goes on with the 21 functions every overlay
 * starts with (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), the shared creature_pick_move.c,
 * in that order (config/units.toml). One object, because
 * creature_pick_move's switch table is 8-aligned after
 * creature_run_script_command's in the same read-only run.
 * creature_step_script.c follows as an object of its own.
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
#include <game/menu/menu.h>

RODATA(0x801eb560, 0x24c)

/* 0xff once record 0's stream counter reached 2. */
DATA(0x801eda78, 0x4, ".bss")
static int fdat_801eda78;

DATA(0x801eda7c, 0x4, ".bss")
static int fdat_801eda7c;

void map_restore_progress();
void map_update_events();
void map_use_item_on_creature(short id);

const FdatHeader fdat_header = {
    0xf,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        (AreaHook)map_use_item_on_creature, map_hook_none, map_hook_none, map_hook_none,
        creature_pick_move, creature_step_script,
        {
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none,
        },
    },
    0x42,
};
