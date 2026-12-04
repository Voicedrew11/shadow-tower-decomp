/*
 * FDAT_092.BIN: the map's handlers. Part of object fdat_092.main, after the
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
#include <game/area/area_ids.h>
#include <maps/fdat.h>
#include <game/menu/menu.h>
#include <game/world/lighting.h>
#include <maps/fdat_092.h>

/* Sets up the area by the second flag word's bits 12..17: the gate scene,
 * table B entry pairs 5/6 and 7/8, and table A entries 38 and 39 (raised
 * out of reach until their flags are set). */
ADDRESS(0x801ed4a0, 0x1e0)
void map_restore_progress(void)
{
    Creature *e48 = &vis_table_a.entries[48];
    AreaObject *d5 = &vis_table_b.entries[5];
    AreaObject *d6 = &vis_table_b.entries[6];
    AreaObject *d7 = &vis_table_b.entries[7];
    AreaObject *d8 = &vis_table_b.entries[8];
    GroundItem *c5 = &vis_table_c.entries[5];
    Creature *e39 = &vis_table_a.entries[39];
    Creature *e38 = &vis_table_a.entries[38];

    if (game_progress.event_flags2.bit.f12 == 1) {
        vis_table_a.entries[40].spawn_chance = 100;
        c5->state = GROUND_ITEM_HIDDEN;
        fdat_801edf54 = 0xff;
    } else {
        fdat_801edf54 = 0;
        c5->state = GROUND_ITEM_HIDDEN;
        e48->status.bytes[3] = 1;
    }
    if (game_progress.event_flags2.bit.f13 == 1) {
        d8->visibility = 2;
        d7->visibility = 2;
        fdat_801edf5c = 0xff;
    } else {
        fdat_801edf5c = 0;
    }
    if (game_progress.event_flags2.bit.f14 == 1) {
        d6->visibility = 2;
        d5->visibility = 2;
        fdat_801edf58 = 0xff;
    } else {
        fdat_801edf58 = 0;
    }
    if (fdat_801edf58 == 0xff && fdat_801edf5c == 0xff)
        fdat_801edf60 = 0xff;
    else
        fdat_801edf60 = 0;
    if (e39->state != CREATURE_STATE_GONE) {
        if (game_progress.event_flags2.bit.f16 == 1) {
            e39->spawn_chance = 100;
            fdat_801edf64 = 0xff;
        } else {
            fdat_801edf64 = 0;
            fdat_801edf6c = e39->position.vy;
            e39->position.vy += 3072;
        }
    }
    if (e38->state != CREATURE_STATE_GONE) {
        if (game_progress.event_flags2.bit.f17 == 1) {
            e38->spawn_chance = 100;
            fdat_801edf68 = 0xff;
        } else {
            fdat_801edf68 = 0;
            fdat_801edf70 = e38->position.vy;
            e38->position.vy += 2560;
        }
    }
}

/*
 * Runs the area: the gate scene once record 14's stream counter is 1;
 * opens table B entry pairs 7/8 and 5/6 once table A entries 32 and 35 are
 * beaten (lighting change when both are); raises entries 39 and 38 when
 * table B entries 14 and 17 are triggered and lowers them back.
 */
ADDRESS(0x801ed680, 0x4a0)
void map_update_events(void)
{
    Creature *e48 = &vis_table_a.entries[48];
    AreaObject *d5 = &vis_table_b.entries[5];
    CreatureType *r14 = &vis_table_a.types[14];
    Creature *e40 = &vis_table_a.entries[40];
    Creature *e39 = &vis_table_a.entries[39];
    Creature *e38 = &vis_table_a.entries[38];
    Creature *e32 = &vis_table_a.entries[32];
    Creature *e35 = &vis_table_a.entries[35];
    AreaObject *d6 = &vis_table_b.entries[6];
    AreaObject *d7 = &vis_table_b.entries[7];
    AreaObject *d8 = &vis_table_b.entries[8];
    AreaObject *d14 = &vis_table_b.entries[14];
    AreaObject *d17 = &vis_table_b.entries[17];

    if (fdat_801edf54 == 0 && game_progress.talk_counts[r14->talk_id] == 1) {
        viewer.state = VIEWER_STATE_SCRIPTED;
        map_play_creature_script();
        if (!(vis_table_c.collected_bits[1] & 0x10000))
            map_offer_item_at_player();
        creature_fade_out_despawn(e48);
        creature_spawn_now(e40);
        e40->fade = -1;
        e40->visibility = 1;
        e40->status.bytes[2] &= 0xf2;
        e40->flags |= CREATURE_FLAG_TALKS;
        creature_force_talk(e40, 1, 0);
        player_turn_to_creature(e40);
        creature_force_talk(e40, 0, 0);
        e40->spawn_chance = 100;
        viewer.state = VIEWER_STATE_NORMAL;
        fdat_801edf54 = 0xff;
        e40->flags &= ~CREATURE_FLAG_TALKS;
        game_progress.event_flags2.word |= 0x1000;
    }
    if (fdat_801edf5c == 0 && e32->hp == 0) {
        d8->visibility = 2;
        d7->visibility = 2;
        fdat_801edf5c = 0xff;
        game_progress.event_flags2.word |= 0x2000;
        if (fdat_801edf58 == 0xff)
            fdat_801edf60 = 1;
    }
    if (fdat_801edf58 == 0 && e35->hp == 0) {
        d6->visibility = 2;
        d5->visibility = 2;
        fdat_801edf58 = 0xff;
        game_progress.event_flags2.word |= 0x4000;
        if (fdat_801edf5c == 0xff)
            fdat_801edf60 = 1;
    }
    if (fdat_801edf60 == 1) {
        if (!game_progress.event_flags.bit.f24)
            lighting.area_mode[AREA_GLOOMY_DOMAIN] = 0x41;
        fdat_801edf60 = 0xff;
    }
    if (fdat_801edf64 == 0 && d14->state == 1) {
        creature_spawn_now(e39);
        e39->fade = -1;
        e39->status.bytes[2] &= 0xf2;
        creature_start_script(e39, 0);
        e39->spawn_chance = 100;
        e39->position.vy += 2560;
        e39->status.bytes[3] = 1;
        e39->zone = vis_table_a.prev_zone;
        fdat_801edf64 = 1;
        game_progress.event_flags2.word |= 0x10000;
    }
    if (fdat_801edf68 == 0 && d17->state == 1) {
        creature_spawn_now(e38);
        e38->fade = -1;
        e38->status.bytes[2] &= 0xf2;
        creature_start_script(e38, 0);
        e38->spawn_chance = 100;
        e38->position.vy += 2560;
        e38->status.bytes[3] = 1;
        e38->zone = vis_table_a.prev_zone;
        fdat_801edf68 = 1;
        game_progress.event_flags2.word |= 0x20000;
    }
    if (fdat_801edf64 == 1 && d14->anim_frame > 3072)
        fdat_801edf64 = 2;
    if (fdat_801edf68 == 1 && d17->anim_frame > 3072)
        fdat_801edf68 = 2;
    if (fdat_801edf64 == 2) {
        if (e39->position.vy <= fdat_801edf6c) {
            e39->status.bytes[3] = 0;
            fdat_801edf64 = 0xff;
        } else {
            e39->position.vy -= 256;
        }
    }
    if (fdat_801edf68 == 2) {
        if (e38->position.vy <= fdat_801edf70) {
            e38->status.bytes[3] = 0;
            fdat_801edf68 = 0xff;
        } else {
            e38->position.vy -= 256;
        }
    }
}
