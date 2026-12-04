/*
 * FDAT_302.BIN: the map's handlers. Part of object fdat_302.main, after the
 * shared creature_scenes.c.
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
#include <game/world/lighting.h>
#include <game/effect/effect.h>
#include <game/input/pad.h>
#include <game/model/model_load.h>

void map_shift_player_and_creatures(int which);
void map_warp_player(void);
void map_set_block_zones(u8 zone);
void map_transform_creature(void);

/* Sets up the area: table B entries 1..6 closed unless their flags are
 * set (entry 9 off when all are open), entries 4 and 5 placed, the scene
 * words cleared. */
ADDRESS(0x801ed4a0, 0x110)
void map_restore_progress(void)
{
    AreaObject *d1 = &vis_table_b.entries[1];
    AreaObject *d9 = &vis_table_b.entries[9];
    Creature *e4 = &vis_table_a.entries[4];
    Creature *e5 = &vis_table_a.entries[5];
    u32 w = game_progress.event_flags.word;

    fdat_801ee46c = 1;
    if (!(w >> 16 & 1)) {
        d1[0].visibility = 2;
        fdat_801ee46c = 0;
    }
    if (!(w >> 18 & 1)) {
        d1[1].visibility = 2;
        fdat_801ee46c = 0;
    }
    if (!(w >> 20 & 1)) {
        d1[2].visibility = 2;
        fdat_801ee46c = 0;
    }
    if (!(w >> 24 & 1)) {
        d1[3].visibility = 2;
        fdat_801ee46c = 0;
    }
    if (!(w >> 27 & 1)) {
        d1[4].visibility = 2;
        fdat_801ee46c = 0;
    }
    if (!(w >> 28 & 1)) {
        d1[5].visibility = 2;
        fdat_801ee46c = 0;
    }
    if (fdat_801ee46c)
        d9->kind = OBJECT_KIND_NONE;
    e4->zone = 1;
    e5->zone = 2;
    fdat_801ee474 = 0;
    fdat_801ee478 = 0;
    fdat_801ee47c = 0;
    fdat_801ee480 = 0;
}

/*
 * Runs the area: with all doors open, table B entry 9's square starts the
 * hall scene; the viewer crossing z 0x46800 / 0x40800 moves the hall
 * along; entries 0, 3 and 5 are kept in range by their distance; entry 0
 * dying starts its scene, entries 3 and 5 leave once beaten.
 */
ADDRESS(0x801ed5b0, 0x46c)
void map_update_events(void)
{
    AreaObject *d9 = &vis_table_b.entries[9];
    Creature *e0 = &vis_table_a.entries[0];
    Creature *e3 = &vis_table_a.entries[3];
    Creature *e5 = &vis_table_a.entries[5];

    if (fdat_801ee46c != 0
        && player_in_centred_rect(d9->position.vx, d9->position.vz, 0xc00, 0xc00, d9->position.vy)) {
        map_warp_player();
        fdat_801ee470 = 1;
    }
    if (viewer.position.vz > 0x46800) {
        map_shift_player_and_creatures(0);
        fdat_801ee470++;
    }
    if (viewer.position.vz < 0x40800) {
        map_shift_player_and_creatures(1);
        fdat_801ee470--;
    }
    if (e0->player_dist_xz >= 0x6000)
        e0->visibility = 2;
    if (e3->player_dist_xz >= 0x6000)
        e3->visibility = 2;
    if (e5->player_dist_xz >= 0x6000)
        e5->visibility = 2;
    if (e0->player_dist_xz <= 0x6000)
        e0->visibility = 0;
    if (e3->player_dist_xz <= 0x6000)
        e3->visibility = 0;
    if (e5->player_dist_xz <= 0x6000)
        e5->visibility = 0;
    if (fdat_801ee478 != 0xff && fdat_801ee470 >= 2)
        fdat_801ee470 = 1;
    if (e0->state == CREATURE_STATE_DYING) {
        e0->state = CREATURE_STATE_ACTIVE;
        e0->status.bytes[3] = 1;
        e0->hurt_timer = -1;
        e0->status.bytes[2] &= 0xea;
        creature_start_script(e0, 6);
        fdat_801ee474 = 1;
    }
    if (fdat_801ee474 == 2)
        map_transform_creature();
    if (fdat_801ee478 == 0 && e3->hp == 0)
        fdat_801ee478 = 1;
    if (fdat_801ee478 == 1 && e3->state == CREATURE_STATE_GONE) {
        e3->flags |= 0x2000000;
        creature_force_talk(e3, 1, 0);
        fdat_801ee478 = 0xff;
    }
    if (fdat_801ee480 == 0 && e5->hp != (e5->type + vis_table_a.types)->max_hp)
        fdat_801ee480 = 1;
    if (fdat_801ee480 == 2 && e5->hp == 0)
        fdat_801ee480 = 3;
    if (fdat_801ee480 == 1) {
        e5->flags |= 0x2000000;
        creature_force_talk(e5, 1, 0);
        fdat_801ee480 = 2;
        e5->flags &= ~0x2000000;
    }
    if (fdat_801ee480 == 3 && e5->state == CREATURE_STATE_GONE) {
        e5->flags |= 0x2000000;
        creature_force_talk(e5, 1, 0);
        fdat_801ee480 = 0xff;
        game_exit_request = 3;
        game_progress.event_flags2.word |= 0x80; /* flag 39: game cleared */
    }
    if (fdat_801ee47c == 1 && viewer.position.vz > 0x41000) {
        viewer.state = VIEWER_STATE_SCRIPTED;
        creature_force_talk(e5, 0, 0);
        e5->status.bytes[3] = 0;
        fdat_801ee47c = 0xff;
        viewer.state = VIEWER_STATE_NORMAL;
        e5->flags &= ~0x2000000;
    }
    if (fdat_801ee47c == 0 && fdat_801ee470 == 3) {
        map_set_block_zones(2);
        e5->spawn_chance = 100;
        e5->status.bytes[3] = 1;
        fdat_801ee47c = 1;
        e5->flags |= 0x2000000;
    }
}
