/*
 * FDAT_182.BIN as one translation unit (WIP module): its handler table,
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
#include <game/world/lighting.h>
#include <game/menu/menu.h>

void map_reset_scene_state();
void map_update_events();
void map_use_item_request_warp(short id);
void map_talk_on_player_death();

const FdatHeader fdat_header = {
    0x17,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_reset_scene_state, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_use_item_request_warp, map_talk_on_player_death, map_hook_none, map_hook_none,
        creature_pick_move, creature_step_script, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
    },
    0x4a,
};

#include "../common/creature_actions.c"
#include "../common/creature_commands.c"
#include "../common/creature_scenes.c"

/* 1 or 2: the gate the event 0x131 opened (map_use_item_request_warp); 0 none. */
DATA(0x801edc50, 0x4, ".bss")
int fdat_801edc50;

void map_warp_player(int gate);

/* Clears the scene statics. */
ADDRESS(0x801ed4a0, 0x14)
void map_reset_scene_state(void)
{
    fdat_801edc50 = 0;
    fdat_801edc54 = 0;
}

/*
 * Runs the opened gate's scene; arms the exit scene (flag 18, area lighting)
 * once table A entry 32 is beaten, then hands the entry to its exit when it
 * dies.
 */
ADDRESS(0x801ed4b4, 0x150)
void map_update_events(void)
{
    Creature *e = &vis_table_a.entries[32];

    if (fdat_801edc50 == 1)
        map_warp_player(0);
    else if (fdat_801edc50 == 2)
        map_warp_player(1);
    if (!(game_progress.event_flags.word >> 18 & 1) && e->hp == 0) {
        viewer.state = VIEWER_STATE_SCRIPTED;
        game_progress.event_flags.word |= 0x40000;
        lighting.area_mode[3] = 0x11;
        lighting.area_mode[20] = 0x11;
        lighting.area_mode[24] = 0x11;
        lighting.area_mode[18] = 0x11;
        fdat_801edc54 = 1;
    }
    if (fdat_801edc54 == 1) {
        player_update_hand_action(0);
        player_update_hand_action(1);
        if (fdat_801edc54 == 1 && e->state == CREATURE_STATE_GONE) {
            viewer.state = VIEWER_STATE_SCRIPTED;
            e->flags |= 0x2000000;
            creature_force_talk(e, 1, 0);
            fdat_801edc54 = 0xff;
            viewer.state = VIEWER_STATE_NORMAL;
        }
    }
}

/* Event 0x131 opens a gate: 2 when the viewer stands in area 3, else 1. */
ADDRESS(0x801ed604, 0x58)
void map_use_item_request_warp(short id)
{
    if (id == 0x131 && fdat_801edc50 == 0) {
        if (viewer.block_record->zone == 3)
            fdat_801edc50 = 2;
        else
            fdat_801edc50 = 1;
        game_progress.item_use_result = 1;
    }
}

#include "../common/creature_pick_move.c"
#include "../common/creature_step_script.c"
