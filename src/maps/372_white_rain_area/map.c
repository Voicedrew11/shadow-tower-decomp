/*
 * FDAT_372.BIN: the map's handlers. Part of object fdat_372.main, after the
 * shared creature_scenes.c.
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
#include <game/area/area_ids.h>
#include <maps/fdat.h>
#include <game/menu/menu.h>
#include <game/world/lighting.h>
#include <maps/fdat_372.h>

/* The scene state: 0 pending, 0xff done (flag 20). */
DATA(0x801eda3c, 0x4, ".bss")
int fdat_801eda3c;

/* Sets up the area: the scene by flag 20, and record 5's flags 0x180 cleared
 * once its stream counter has started. */
ADDRESS(0x801ed4a0, 0x70)
void map_restore_progress(void)
{
    CreatureType *r = &vis_table_a.types[5];

    if (!game_progress.event_flags.bit.f20)
        fdat_801eda3c = 0;
    else
        fdat_801eda3c = 0xff;
    if (game_progress.talk_counts[r->talk_id] != 0)
        r->actions &= ~0x180;
}

/* Until record 5's stream counter starts, the viewer passing z 311296
 * sends table A entry 32; beaten, it changes the lighting of four areas
 * (flag 20) and leaves. */
ADDRESS(0x801ed510, 0x178)
void map_update_events(void)
{
    Creature *e = &vis_table_a.entries[32];
    CreatureType *r = &vis_table_a.types[5];

    if (game_progress.talk_counts[r->talk_id] == 0 && viewer.position.vz > 311296) {
        viewer.state = VIEWER_STATE_SCRIPTED;
        creature_force_talk(e, 0, 0);
        e->hit = 1;
        viewer.state = VIEWER_STATE_NORMAL;
        e->flags &= ~CREATURE_FLAG_TALKS;
        r->actions &= ~0x180;
    }
    if (fdat_801eda3c == 0 && e->hp == 0) {
        fdat_801eda3c = 1;
        lighting.area_mode[AREA_IMPURE_POOL_AREA] = 0x11;
        lighting.area_mode[AREA_SUNKEN_RIVER_AREA] = 0x11;
        lighting.area_mode[AREA_WATERY_LABYRINTH_AREA] = 0x11;
        lighting.area_mode[AREA_WHITE_RAIN_AREA] = 0x11;
        game_progress.event_flags.word |= 0x100000;
    }
    if (fdat_801eda3c == 1 && e->state == CREATURE_STATE_GONE) {
        viewer.state = VIEWER_STATE_SCRIPTED;
        e->flags |= CREATURE_FLAG_TALKS;
        creature_force_talk(e, 1, 0);
        fdat_801eda3c = 0xff;
        viewer.state = VIEWER_STATE_NORMAL;
    }
}

/*
 * The entry's move picker, creature_pick_move with one addition: kind 5 waits
 * (action 128) while its record's stream counter is 0.
 */
ADDRESS(0x801ed688, 0x27c)
void map_pick_creature_move(void)
{
    Creature *e = vis_table_a.current;
    CreatureType *r = vis_table_a.current_type;
    u16 wall;
    int d;
    short x;
    short z;
    short dx;
    short dz;

    if (e->script_state == 0xf0 || e->script_state == 0)
        return;
    creature_choose_action();
    if (e->type == 5 && game_progress.talk_counts[r->talk_id] == 0)
        e->action = CREATURE_ACTION_DORMANT;
    creature_pick_weighted_script();
    switch (e->action) {
    case CREATURE_ACTION_TURN_AWAY:
        wall = e->wall_heading;
        if ((short)wall == 0x7fff) {
            e->unk5A = e->target_heading = (e->player_heading + 2048) & 0xfff;
        } else {
            d = (((e->player_heading + 2048) & 0xfff) - wall + 1024) & 0xfff;
            if (d < 1024 || d > 3072)
                e->unk5A = e->target_heading = (wall + 3072) & 0xfff;
            else
                e->unk5A = e->target_heading = (wall + 1024) & 0xfff;
        }
        break;
    case 2:
    case 4:
    case 16:
    case 32:
        e->unk5A = e->target_heading = e->player_heading;
        break;
    default:
        e->unk5A = e->target_heading = e->rotation.vy;
        break;
    }
    if (e->action != CREATURE_ACTION_TURN_AWAY)
        e->wall_heading = 0x7fff;
    if (vis_records[e->block].heading_bias_x != 0 || vis_records[e->block].heading_bias_z != 0) {
        x = rcos(e->target_heading - 1024) >> 5;
        z = rsin(e->target_heading - 1024) >> 5;
        dx = x + vis_records[e->block].heading_bias_x;
        dz = z + vis_records[e->block].heading_bias_z;
        e->target_heading = (ratan2(dz, dx) + 1024) & 0xfff;
        x = rcos(e->unk5A) >> 5;
        z = rsin(e->unk5A) >> 5;
        dx = x + vis_records[e->block].heading_bias_x;
        dz = z + vis_records[e->block].heading_bias_z;
        e->unk5A = ratan2(dz, dx);
    }
}
