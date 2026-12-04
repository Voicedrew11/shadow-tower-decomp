/*
 * FDAT_242.BIN: the map's later handlers. Part of object fdat_242.main,
 * after the shared creature_pick_move.c.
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

/*
 * The step of the overlay's entries, like creature_step_script: entry record 0
 * restarts script 0 at the end of a run until stream counter 12 starts.
 */
ADDRESS(0x801edd54, 0xe8)
void map_step_creature(void)
{
    Creature *e = vis_table_a.current;

    e->anim_frame += e->anim_step;
    if (creature_step_hurt_timer(e) == 1)
        return;
    if (e->anim_step >= 0 ? (short)e->anim_frame >= 4096 : (short)e->anim_frame <= 0) {
        if (e->type == 0 && game_progress.talk_counts[12] == 0) {
            creature_start_script(e, 0);
        } else {
            e->script_state = 0xff;
            creature_pick_move();
        }
    }
    if (e->script != NULL) {
        creature_run_script_command(e);
        e->script_state = 0xf0;
    }
}

/* In area 0, unless the scene was played, hands table A entry 48 to its
 * exit once its record's stream counter has started. */
ADDRESS(0x801ede3c, 0x80)
void map_talk_on_player_death(void)
{
    Creature *e;
    CreatureType *r;

    e = &vis_table_a.entries[48];
    r = &vis_table_a.types[0];

    if (game_progress.talk_counts[r->talk_id] != 0 && fdat_801ee0b4 != 4
        && vis_table_a.zone == 0) {
        game_progress.talk_counts[r->talk_id] = 1;
        e->flags |= CREATURE_FLAG_TALKS;
        creature_force_talk(e, 1, 1);
    }
}

/* Slows texture animations 0 and 1 every 4th frame for 32 frames, then
 * stops them and ends the scene. */
ADDRESS(0x801edebc, 0x70)
void map_wind_down_texanims(void)
{
    StTexAnim *t0 = &world_state.texanim[0];
    StTexAnim *t1 = &world_state.texanim[1];

    if (fdat_801ee0b0 < 32) {
        if ((fdat_801ee0b0 & 3) == 0) {
            t0->period++;
            t1->period++;
        }
        fdat_801ee0b0++;
    } else {
        t0->area = 0xfe;
        t1->area = 0xfe;
        fdat_801ee0b4 = 3;
    }
}

/* Moves the finished texture animation's pages and palette rows into
 * place and ends the exit scene. */
ADDRESS(0x801edf2c, 0x184)
void map_move_texture_pages(void)
{
    RECT a = {496, 0, 16, 64};
    RECT b = {480, 160, 16, 96};
    RECT c = {800, 224, 32, 32};
    RECT d = {512, 485, 16, 1};
    RECT e = {512, 486, 16, 1};
    RECT f = {0, 490, 256, 1};
    u32 flags;

    MoveImage(&a, 480, 0);
    MoveImage(&b, 480, 64);
    MoveImage(&c, 768, 224);
    MoveImage(&d, 512, 483);
    MoveImage(&e, 512, 484);
    MoveImage(&f, 0, 490);
    flags = vis_lists.floor_kinds_off;
    fdat_801ee0b4 = 4;
    vis_lists.floor_kinds_off = flags | 8;
}
