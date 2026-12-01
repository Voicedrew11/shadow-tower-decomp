/*
 * FDAT_332.BIN as one translation unit (WIP module): its handler table,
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
#include <LIBGPU.H>
#include <game/menu/menu.h>
#include <game/world/lighting.h>

void map_update_events();
void map_restore_progress();
void map_step_creature();

const FdatHeader fdat_header = {
    0x26,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        creature_pick_move, map_step_creature, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
    },
    0x59,
};

#include "../common/creature_actions.c"
#include "../common/creature_commands.c"
#include "../common/creature_scenes.c"

/* Once table A entry 33 dies (scene word 0): the lighting of six areas
 * changes, the entry comes back (flag 16) and entries 4 and 5, if active,
 * die with it. */
ADDRESS(0x801ed4a0, 0x174)
void map_update_events(void)
{
    Creature *e33 = &vis_table_a.entries[33];
    Creature *e4 = &vis_table_a.entries[4];
    Creature *e5 = &vis_table_a.entries[5];
    int state = e33->state;

    if (state == 5 && fdat_801edb3c == 0) {
        lighting.area_mode[11] = 0x11;
        lighting.area_mode[27] = 0x11;
        lighting.area_mode[12] = 0x11;
        lighting.area_mode[28] = 0x11;
        lighting.area_mode[15] = 0x11;
        lighting.area_mode[33] = 0x11;
        e33->state = CREATURE_STATE_ACTIVE;
        e33->status.bytes[3] = 1;
        e33->hurt_timer = -1;
        fdat_801edb3c = 1;
        game_progress.event_flags.word |= 0x10000;
        e33->status.bytes[2] &= 0xea;
        if (e4->state == CREATURE_STATE_ACTIVE) {
            e4->state = state;
            e4->hp = 0;
            e4->status.bytes[2] |= 0x15;
            creature_start_script(e4, 5);
            creature_roll_drops(e4);
            creature_award_kill_bonuses(e4);
            e4->hurt_timer = 0x1000;
            viewer.creatures_killed++;
        }
        if (e5->state == CREATURE_STATE_ACTIVE) {
            e5->state = state;
            e5->hp = 0;
            e5->status.bytes[2] |= 0x15;
            creature_start_script(e5, 5);
            creature_roll_drops(e5);
            creature_award_kill_bonuses(e5);
            e5->hurt_timer = 0x1000;
            viewer.creatures_killed++;
        }
    }
}

/* The scene state: 0 idle, 1 armed, 2 done (flag 48). */
DATA(0x801edb3c, 0x4, ".bss")
int fdat_801edb3c;

/* Sets up the area by flag 48: table A entry 33 dead with its drop chances,
 * or table B entry 3 retired and entry 33 shown. */
ADDRESS(0x801ed614, 0xac)
void map_restore_progress(void)
{
    AreaObject *b = &vis_table_b.entries[3];
    Creature *e = &vis_table_a.entries[33];

    if (game_progress.event_flags.bit.f16) {
        if (e->state != CREATURE_STATE_GONE) {
            e->drop_chance0 = 20;
            e->drop_chance1 = 30;
            e->state = CREATURE_STATE_GONE;
            e->drop_chance2 = 100;
            creature_roll_drops(e);
            creature_award_kill_bonuses(e);
        }
        fdat_801edb3c = 2;
    } else {
        fdat_801edb3c = 0;
        b->kind = OBJECT_KIND_NONE;
        e->flags &= ~0x2000000;
    }
}

#include "../common/creature_pick_move.c"
