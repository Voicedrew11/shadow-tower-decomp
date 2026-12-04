/*
 * FDAT_022.BIN: the handlers retail links after the shared
 * creature_step_script.c. Object fdat_022.hand_over_item, a translation unit
 * of its own.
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
#include <maps/fdat.h>
#include <game/menu/menu.h>
#include <game/item/item.h>
#include <game/world/world.h>

/*
 * Entry 48 plays animation 6 and turns its arm up a frame at a time; table
 * C item 5 (6 once 5 is taken) rides on vertex 0x15a until the arm is up.
 * Then the view settles, the entry leaves, the item drops and flag 25 is
 * set.
 */
ADDRESS(0x801ed8f0, 0x1e0)
void map_hand_over_item(void)
{
    Creature *e = &vis_table_a.entries[48];
    GroundItem *c5 = &vis_table_c.entries[5];
    GroundItem *c6 = &vis_table_c.entries[6];
    GroundItem *c;
    SVECTOR v;
    SVECTOR unused;

    creature_start_script(e, 6);
    c = c5;
    if (vis_table_c.collected_bits[c5->item / 32] & (1 << (c5->item % 32)))
        c = c6;
    do {
        e->anim_frame += e->anim_step;
        if ((s16)e->anim_frame >= 0x1000)
            e->anim_frame = 0xfff;
        anim_get_vertex(e->model_slot + 128, e->anim, (s16)e->anim_frame, 0x15a, &v);
        c->position.vx = e->position.vx - v.vz;
        c->position.vy = e->position.vy + v.vy;
        c->position.vz = e->position.vz + v.vx;
        world_run_frame(NULL, &viewer.view_rot, 0);
    } while ((s16)e->anim_frame != 0xfff);
    c->state = GROUND_ITEM_RESTING;
    viewer.rotation.vx = viewer.view_rot.vx + viewer.rot_offset.halves[0] + viewer.shake_pitch + viewer.fall_pitch;
    viewer.rotation.vy = viewer.view_rot.vy + viewer.rot_offset.halves[1] + viewer.shake_yaw + viewer.yaw_adjust;
    viewer.rotation.vz = viewer.view_rot.vz + viewer.roll_offset + viewer.shake_roll + viewer.roll_adjust;
    viewer.camera_rot.vx = 4096 - viewer.rotation.vx;
    viewer.camera_rot.vy = 4096 - viewer.rotation.vy;
    viewer.camera_rot.vz = 4096 - viewer.rotation.vz;
    RotMatrixZYX(&viewer.camera_rot, &viewer.camera_matrix);
    creature_fade_out_despawn(e);
    ground_item_pick_up(c, 1);
    game_progress.event_flags.word |= 0x2000000;
}
