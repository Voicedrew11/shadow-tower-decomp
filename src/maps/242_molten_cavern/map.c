/*
 * FDAT_242.BIN: the map's handlers. Part of object fdat_242.main, after the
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
#include <LIBGPU.H>
#include <game/menu/menu.h>
#include <game/world/lighting.h>
#include <game/creature/creature.h>
#include <maps/fdat_242.h>

/* Sets up the area by flag 17 and the stream counters of records 12 and
 * 13: entries 48..50, the gate scene stage fdat_801ee0b8 and table B
 * entry 2. */
ADDRESS(0x801ed4e0, 0x23c)
void map_restore_progress(void)
{
    Creature *e48 = &vis_table_a.entries[48];
    Creature *e50 = &vis_table_a.entries[50];
    Creature *e49 = &vis_table_a.entries[49];
    AreaObject *d2 = &vis_table_b.entries[2];
    int n;

    if (game_progress.event_flags.word >> 17 & 1) {
        fdat_801ee0bc = 2;
        e48->state = CREATURE_STATE_GONE;
        fdat_801ee0b4 = 4;
    } else {
        fdat_801ee0bc = 1;
        texanim_clear_all();
        fdat_801ee0b4 = 0;
        e48->status.bytes[3] = 2;
        vis_table_a.entries[33].spawn_chance = 0;
    }
    n = game_progress.talk_counts[13];
    if (n == 0)
        fdat_801ee0b8 = 0;
    else if (n == 1) {
        if (game_progress.talk_counts[12] == 0)
            fdat_801ee0b8 = n;
        else
            fdat_801ee0b8 = 2;
    } else if (n == 2)
        fdat_801ee0b8 = 3;
    else {
        fdat_801ee0b8 = 4;
        d2->params.door.lock = DOOR_UNLOCKED;
    }
    if (game_progress.talk_counts[13] >= 2)
        e50->flags &= ~CREATURE_FLAG_TALKS;
    if (game_progress.talk_counts[13] == 3)
        e49->flags &= ~CREATURE_FLAG_TALKS;
    if (game_progress.talk_counts[12] == 1)
        e48->flags &= ~CREATURE_FLAG_TALKS;
    if (fdat_801ee0b8 == 2) {
        fdat_801ee0b8 = 3;
        game_progress.talk_counts[13]++;
    }
    switch (fdat_801ee0b8) {
    case 0:
        e50->spawn_chance = 100;
        e49->spawn_chance = 0;
        break;
    case 3:
        e50->spawn_chance = 0;
        e49->spawn_chance = 100;
        break;
    case 1:
        e50->home_facing = (e50->home_facing + 2048) & 0xfff;
    case 4:
        e50->spawn_chance = 0;
        e49->spawn_chance = 0;
        break;
    }
    e49->status.bytes[3] = 1;
    e50->status.bytes[3] = 1;
}

/*
 * Runs the area: table B entries 4 then 3 open the exit scene
 * (map_wind_down_texanims, flag 17), which ends once the viewer leaves area 3; the
 * viewer standing on records 294, 160, 292 and 326 steps the gate
 * scene through entries 50, 48, 50 and 49; and the texture animation
 * starts or its pages are moved.
 */
ADDRESS(0x801ed71c, 0x388)
void map_update_events(void)
{
    AreaObject *d4 = &vis_table_b.entries[4];
    Creature *e48 = &vis_table_a.entries[48];
    AreaObject *d3 = &vis_table_b.entries[3];
    Creature *e33 = &vis_table_a.entries[33];
    Creature *e50 = &vis_table_a.entries[50];
    Creature *e49 = &vis_table_a.entries[49];
    AreaObject *d2 = &vis_table_b.entries[2];

    if (fdat_801ee0b4 == 0 && d4->state == 0xff) {
        d3->state = 12;
        fdat_801ee0b4 = 1;
        game_progress.event_flags.word |= 0x20000;
    }
    if (fdat_801ee0b4 == 1 && d3->state == 0xff)
        fdat_801ee0b4 = 2;
    if (fdat_801ee0b4 == 2)
        map_wind_down_texanims();
    if (fdat_801ee0b4 == 3 && viewer.block_record->zone != 3) {
        map_move_texture_pages();
        creature_despawn(e48);
        e33->spawn_chance = 100;
    }
    if (fdat_801ee0b8 == 0 && viewer.block == 294) {
        creature_force_talk(e50, 0, 0);
        creature_start_script(e50, 0);
        creature_fade_out_despawn(e50);
        e50->state = CREATURE_STATE_WAITING;
        e50->spawn_chance = 0;
        fdat_801ee0b8 = 1;
        e50->home_facing = (e50->home_facing + 2048) & 0xfff;
    }
    if (fdat_801ee0b8 == 1 && viewer.block == 160) {
        creature_force_talk(e48, 0, 0);
        fdat_801ee0b8 = 2;
        e50->spawn_chance = 100;
        e48->flags &= ~CREATURE_FLAG_TALKS;
    }
    if (fdat_801ee0b8 == 2 && viewer.block == 292) {
        creature_force_talk(e50, 0, 0);
        creature_start_script(e50, 0);
        creature_fade_out_despawn(e50);
        fdat_801ee0b8 = 3;
        e49->spawn_chance = 100;
        e50->flags &= ~CREATURE_FLAG_TALKS;
    }
    if (fdat_801ee0b8 == 3 && viewer.block == 326) {
        creature_force_talk(e49, 0, 0);
        creature_start_script(e49, 0);
        play_unlock_sound();
        d2->params.door.lock = DOOR_UNLOCKED;
        creature_fade_out_despawn(e49);
        fdat_801ee0b8 = 4;
        e49->flags &= ~CREATURE_FLAG_TALKS;
    }
    if (fdat_801ee0bc == 1) {
        RECT a = {480, 64, 64, 96};
        RECT b = {512, 483, 16, 1};

        texanim_start(&a, 0, 4, 2, AREA_MOLTEN_CAVERN);
        texanim_start(&b, 2, 1, 49, AREA_MOLTEN_CAVERN);
        fdat_801ee0bc = 0;
    } else if (fdat_801ee0bc == 2 && area_state.loading == 0) {
        map_move_texture_pages();
        fdat_801ee0bc = 0;
    }
}

/* Using item 270 opens the armed gate: table A entry 50 dies, 49 wakes, and
 * record stream counter 13 advances. */
ADDRESS(0x801edaa4, 0x6c)
void map_use_item_advance_scene(short id)
{
    Creature *e = &vis_table_a.entries[50];

    if (id == ITEM_SACRED_FEATHER && fdat_801ee0b8 == 2) {
        fdat_801ee0b8 = 3;
        e->state = CREATURE_STATE_GONE;
        vis_table_a.entries[49].spawn_chance = 100;
        e->flags &= ~CREATURE_FLAG_TALKS;
        game_progress.talk_counts[13]++;
    }
}
