/*
 * FDAT_112.BIN as one translation unit (WIP module): its handler table,
 * the 21 functions every overlay starts with (src/maps/common/creature_actions.c,
 * fdat_common.inc, fdat_common_b.inc), then its map handlers through the
 * shared creature_pick_move. One object, because creature_pick_move's switch table
 * is 8-aligned after creature_run_script_command's in the same read-only run.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <st/cd.h>
#include <st/gfx.h>
#include <st/anim.h>
#include <st/sound.h>
#include <st/data.h>
#include <st/hud.h>
#include <st/xa.h>
#include <st/vis.h>
#include <st/fdat.h>
#include <st/menu.h>

RODATA(0x801eb560, 0x24c)

void map_restore_progress();
void map_step_creature();

const FdatHeader fdat_header = {
    0x10,
    {
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        creature_pick_move, map_step_creature, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
    },
    0x43,
};

#include "../maps/common/creature_actions.c"
#include "../maps/common/creature_commands.c"
#include "../maps/common/creature_scenes.c"

/* Sets up the area: table C item 7, and table A entry 48 by flags 14 and 7
 * and the count of item 303. */
ADDRESS(0x801ed4a0, 0x8c)
void map_restore_progress(void)
{
    Creature *e;

    vis_table_c.entries[7].state = GROUND_ITEM_HIDDEN;
    e = &vis_table_a.entries[48];
    if (game_progress.event_flags.bit.f14 == 1 || inventory.counts[303].count == 1)
        e->state = CREATURE_STATE_GONE;
    if (game_progress.event_flags.bit.f7 == 1) {
        e->status.bytes[3] = 0;
        e->flags &= ~0x2000000;
    } else {
        e->status.bytes[3] = 2;
    }
}

#include "../maps/common/creature_pick_move.c"
