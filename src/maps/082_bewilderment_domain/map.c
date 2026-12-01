/*
 * FDAT_082.BIN as one translation unit (WIP module): its handler table,
 * the 21 functions every overlay starts with (src/maps/common/creature_actions.c,
 * creature_commands.c, creature_scenes.c), then its map handlers through the
 * shared creature_pick_move. One object, because creature_pick_move's switch table
 * is 8-aligned after creature_run_script_command's in the same read-only run.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/cd/cd.h>
#include <game/gfx/gfx.h>
#include <game/anim/anim.h>
#include <game/sound/sound.h>
#include <game/core/data.h>
#include <game/ui/hud.h>
#include <game/sound/xa.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <game/menu/menu.h>

void map_restore_progress();
void map_update_events();

const FdatHeader fdat_header = {
    0xd,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        creature_pick_move, creature_step_script, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
    },
    0x40,
};

#include "../common/creature_actions.c"
#include "../common/creature_commands.c"
#include "../common/creature_scenes.c"

/* The scene state: 0 pending, 0xff done. */
DATA(0x801ed87c, 0x4, ".bss")
int fdat_801ed87c;

/* Sets up the area: the scene is pending unless table A entry 48 is dying
 * or record 0's stream counter has started. */
ADDRESS(0x801ed4a0, 0x58)
void map_restore_progress(void)
{
    Creature *e = &vis_table_a.entries[48];
    CreatureType *r = &vis_table_a.types[0];

    if (e->state != CREATURE_STATE_GONE && game_progress.talk_counts[r->talk_id] == 0)
        fdat_801ed87c = 0;
    else
        fdat_801ed87c = 0xff;
}

/* While pending: ends the scene once entry 48 is beaten, and turns it into
 * item 0x116 once record 0's stream counter reaches 1. */
ADDRESS(0x801ed4f8, 0x90)
void map_update_events(void)
{
    Creature *e = &vis_table_a.entries[48];
    CreatureType *r = &vis_table_a.types[0];

    if (fdat_801ed87c == 0) {
        if (e->hp == 0)
            fdat_801ed87c = 0xff;
        if (game_progress.talk_counts[r->talk_id] == 1) {
            creature_drop_item(e, 0x116);
            creature_fade_out_despawn(e);
            fdat_801ed87c = 0xff;
        }
    }
}

#include "../common/creature_pick_move.c"
#include "../common/creature_step_script.c"
