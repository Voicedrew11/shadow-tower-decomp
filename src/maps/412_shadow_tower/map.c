/*
 * FDAT_412.BIN as one translation unit (WIP module): its handler table,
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

const FdatHeader fdat_header = {
    0x2e,
    {
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        creature_pick_move, creature_step_script, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
    },
    0x61,
};

#include "../maps/common/creature_actions.c"
#include "../maps/common/creature_commands.c"
#include "../maps/common/creature_scenes.c"

/* Marks table B entry 21 once flag 39 (word 1, bit 7) is set. */
ADDRESS(0x801ed4a0, 0x2c)
void map_restore_progress(void)
{
    AreaObject *b = &vis_table_b.entries[21];

    if (game_progress.event_flags2.bit.f7)
        b->kind = OBJECT_KIND_NONE;
}

#include "../maps/common/creature_pick_move.c"
#include "../maps/common/creature_step_script.c"
