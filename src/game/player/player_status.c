/*
 * Player status: death (killing the player, the fall death), submersion,
 * the reach and range queries, the state reset and equipment reload, and
 * the timed status levels. Ends with area_load_set_blocking, an area-load
 * request retail links here.
 * ST.EXE object st.player_status.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <stdarg.h>
#include <kf/lib/null.h>
#include <RAND.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <INLINE_C.H>
#include <psyq/libc.h>
#include <game/cd/cd.h>
#include <game/anim/anim.h>
#include <game/core/data.h>
#include <game/effect/effect.h>
#include <game/gfx/gfx.h>
#include <game/ui/hud.h>
#include <game/world/lighting.h>
#include <game/menu/menu.h>
#include <game/player/player.h>
#include <game/core/scratch.h>
#include <game/sound/sound.h>
#include <game/world/vis.h>
#include <game/gfx/tim.h>
#include <game/save/card.h>
#include <game/item/item.h>
#include <game/menu/menu_main.h>
#include <game/area/area.h>
#include <game/object/object.h>
#include <game/player/stats.h>
#include <game/math/math.h>
#include <game/area/area_ids.h>

/* Kills the player (state 4). */
ADDRESS(0x8003bd14, 0x9c)
void player_kill(int unused)
{
    (void)unused;
    if (viewer.state != VIEWER_STATE_DYING) {
        viewer.state = VIEWER_STATE_DYING;
        viewer.hp = 0;
        play_death_sound();
        world_state.no_plane_test = 1;
        viewer.death_timer = 0;
        viewer.unk17C = 170;
        viewer.death_pitch_step = (-1024 - (viewer.rotation.vx & 0x7ff)) / 24;
    }
}

ADDRESS(0x8003bdb0, 0x60)
void player_check_fall_death(void)
{
    if (viewer.vertical_speed >= 1152 && vis_lists.floor_dist >= 1600) {
        player_kill(0);
        viewer.fall_death = 1;
    }
}

ADDRESS(0x8003be10, 0xa4)
void player_update_submersion(void)
{
    if (vis_lists.surface_y != 0x80000) {
        if (vis_lists.surface_y < viewer.position.vy) {
            viewer.submerged = 1;
        } else {
            viewer.submerged = 0;
        }
    }
    if (vis_lists.acid_surface_y != 0x80000) {
        if (vis_lists.acid_surface_y < viewer.position.vy) {
            viewer.submerged_acid = 1;
        } else {
            viewer.submerged_acid = 0;
        }
    }
    if (area_state.loaded_area == AREA_IMPURE_POOL_AREA && viewer.block == 327) {
        viewer.submerged_acid = 0;
    }
}

/* The viewer's distance to `t` when it is within t's reach, else -1. */
ADDRESS(0x8003beb4, 0x14c)
int player_distance_in_reach(CollisionState *t)
{
    int dx;
    int dz;
    int dist;

    dx = viewer.position.vx - t->position.vx;
    if (dx >= -10240 && dx <= 10240) {
        dz = viewer.position.vz - t->position.vz;
        if (dz >= -10240 && dz <= 10240) {
            dist = SquareRoot0(dx * dx + dz * dz);
            if (dist - t->speed * rcos(t->heading - (short)ratan2(dz, dx)) / 4096 < t->radius + 256) {
                if (viewer.position.vy + 1600 < t->position.vy) {
                    if (viewer.position.vy + 1600 < t->position.vy - t->height) {
                        return -1;
                    }
                } else if (t->position.vy < viewer.position.vy) {
                    return -1;
                }
                return dist;
            }
        }
    }
    return -1;
}

ADDRESS(0x8003c000, 0x54)
int player_distance_within_wide(int x, int y, int z, int range, int kind)
{
    return vector_distance_xz_within_rev((VECTOR *)&viewer.position.vx, x, y, z, range + 256, 1000, kind);
}

ADDRESS(0x8003c054, 0x8c)
void player_reset_state(void)
{
    viewer.bob_offset = 0;
    viewer.bob_phase = 0;
    viewer.eye_height_adjust = 0;
    viewer.unk239 = 0;
    viewer.vertical_speed = 0;
    viewer.state = VIEWER_STATE_NORMAL;
    viewer.roll_adjust = 0;
    viewer.yaw_adjust = 0;
    viewer.fall_pitch = 0;
    viewer.shake_roll = 0;
    viewer.shake_yaw = 0;
    viewer.shake_pitch = 0;
    viewer.roll_offset = 0;
    viewer.rot_offset.halves[1] = 0;
    viewer.rot_offset.halves[0] = 0;
    viewer.rotation = viewer.view_rot;
    viewer.shot_magic[0] = 255;
    viewer.shot_magic[1] = 255;
    viewer.submerged_acid = 0;
    viewer.submerged = 0;
    vis_lists.floor_kinds = 0;
    viewer.shake_timer = -1;
}

ADDRESS(0x8003c0e0, 0x9c)
void player_reload_equipment(void)
{
    player_load_equipment_model(viewer.equipment[EQUIP_SLOT_RIGHT_HAND], 0, 0);
    player_load_equipment_model(viewer.equipment[EQUIP_SLOT_LEFT_HAND], 1, 0);
    player_load_equipment_model(viewer.equipment[EQUIP_SLOT_RIGHT_RESERVE], 2, 0);
    player_load_equipment_model(viewer.equipment[EQUIP_SLOT_LEFT_RESERVE], 3, 0);
    player_load_magic(viewer.equipment[EQUIP_SLOT_RIGHT_MAGIC], 0);
    player_load_magic(viewer.equipment[EQUIP_SLOT_LEFT_MAGIC], 1);
    player_reset_state();
    player_recalc_stats();
    lighting.last_area = 255;
}

/*
 * Steps a status timer: the level climbs by one towards its peak, then the
 * peak clears and the level falls back to 0. Returns max scaled by the level
 * over `ramp` (max once the level reaches it), or -1 when the timer is idle;
 * the new values are stored only when `apply` is set.
 */
ADDRESS(0x8003c17c, 0xd0)
short player_step_status_timer(short *level, short *peak, int ramp, int max, int apply)
{
    short p;
    short l;
    short v;

    l = *level;
    p = 0;
    if (peak) {
        p = *peak;
    }
    if (l != 0 || p != 0) {
        if (l < p) {
            l++;
        } else {
            p = 0;
            l--;
        }
        if (l < ramp) {
            v = l * max / ramp;
        } else {
            v = max;
        }
        if (apply) {
            *level = l;
            if (peak) {
                *peak = p;
            }
        }
        return v;
    }
    return -1;
}

/* Steps the status timers and the damage fades once per frame. */
ADDRESS(0x8003c24c, 0x710)
void player_update_status(int apply)
{
    short level;

    if (viewer.red_fade != 0) {
        viewer.red_fade -= viewer.red_fade_step;
        if (viewer.red_fade < 0) {
            viewer.red_fade = 0;
        }
        if (viewer.red_fade >= 4096) {
            level = 4096;
        } else {
            level = viewer.red_fade;
        }
        fade_add_color(60, 0, 0, level, 1);
    }
    if (viewer.yellow_fade != 0) {
        viewer.yellow_fade -= viewer.yellow_fade_step;
        if (viewer.yellow_fade < 0) {
            viewer.yellow_fade = 0;
        }
        if (viewer.yellow_fade >= 4096) {
            level = 4096;
        } else {
            level = viewer.yellow_fade;
        }
        fade_add_color(60, 60, 0, level, 1);
    }

    level = player_step_status_timer(&viewer.timers.halves[0][0], &viewer.timers.halves[0][1], 20, 4096, apply);
    if (level != -1) {
        fade_add_color(0, 40, 0, level, 1);
        if (viewer.timers.words[0] == 0) {
            viewer.status_flags &= ~STATUS_POISON;
        }
    }
    level = player_step_status_timer(&viewer.timers.halves[1][0], &viewer.timers.halves[1][1], 20, 4096, apply);
    if (level != -1) {
        if ((viewer.timers.halves[1][0] & 3) == 3) {
            level = 4096;
        } else {
            level -= 512;
        }
        fade_add_color(40, 40, 0, level, 1);
        player_stop_motion();
        vis_table_b.push_x = vis_table_b.push_y = vis_table_b.push_z = 0;
        vis_lists.floor_push_x = vis_lists.floor_push_y = vis_lists.floor_push_z = 0;
        viewer.push_x = viewer.push_y = viewer.push_z = vis_table_a.push_x = vis_table_a.push_y =
            vis_table_a.push_z = 0;
        if (viewer.timers.words[1] == 0) {
            viewer.status_flags &= ~STATUS_PARALYZE;
        }
    }
    level = player_step_status_timer(&viewer.timers.halves[2][0], &viewer.timers.halves[2][1], 0, 4096, apply);
    if (level != -1) {
        fade_add_color(20, 20, 20, level, 2);
        if (viewer.timers.words[2] == 0) {
            viewer.status_flags &= ~STATUS_DARK;
            lighting.row_request |= 4;
        }
    }
    level = player_step_status_timer(&viewer.timers.halves[3][0], &viewer.timers.halves[3][1], 20, 4096, apply);
    if (level != -1) {
        if (viewer.timers.words[3] == 0) {
            viewer.status_flags &= ~STATUS_SLOW;
            player_compute_derived_stats(0);
            PLAYER_CLAMP_HP();
        }
    }
    level = player_step_status_timer(&viewer.timers.halves[4][0], &viewer.timers.halves[4][1], 20, 4096, apply);
    if (level != -1) {
        fade_add_color(40, 0, 20, level, 1);
        if (viewer.timers.words[4] == 0) {
            viewer.status_flags &= ~STATUS_CURSED;
            player_compute_derived_stats(0);
            PLAYER_CLAMP_HP();
        }
    }
    if (viewer.submerged) {
        fade_add_color(0, 0, 40, 4096, 1);
    }
    if (viewer.submerged_acid) {
        fade_add_color(40, 40, 0, 4096, 1);
    }
    level = player_step_status_timer(&viewer.timers.halves[5][0], &viewer.timers.halves[5][1], 0, 4096, apply);
    if (level != -1) {
        lighting.row_request |= 0x10;
        lighting.column_request |= 2;
        if (viewer.timers.words[5] == 0) {
            viewer.status_flags &= ~0x20000;
            viewer.status_flags &= ~0x10000;
        }
    }
    level = player_step_status_timer(&viewer.timers.halves[6][0], &viewer.timers.halves[6][1], 0, 4096, apply);
    if (level != -1) {
        if (viewer.timers.words[6] == 0) {
            viewer.status_flags &= ~STATUS_CREATURES_HALTED;
        }
    }
    level = player_step_status_timer(&viewer.timers.halves[7][0], &viewer.timers.halves[7][1], 0, 4096, apply);
    if (level != -1) {
        if (viewer.timers.words[7] == 0) {
            viewer.status_flags &= ~STATUS_FIRE_WARD;
        }
    }
    level = player_step_status_timer(&viewer.timers.halves[8][0], &viewer.timers.halves[8][1], 0, 4096, apply);
    if (level != -1) {
        if (viewer.timers.words[8] == 0) {
            viewer.status_flags &= ~STATUS_POISON_WARD;
        }
    }
    level = player_step_status_timer(&viewer.timers.halves[9][0], &viewer.timers.halves[9][1], 0, 4096, apply);
    if (level != -1) {
        if (viewer.timers.words[9] == 0) {
            viewer.status_flags &= ~STATUS_ATTACK_BOOST;
        }
    }
    level = player_step_status_timer(&viewer.timers.halves[10][0], &viewer.timers.halves[10][1], 0, 4096, apply);
    if (level != -1) {
        lighting.force_first_column = 1;
        lighting.row_request |= 0x20;
        lighting.column_request |= 1;
        if (viewer.timers.words[10] == 0) {
            viewer.status_flags &= ~0x400000;
        }
    }
    level = player_step_status_timer(&viewer.timers.halves[11][0], &viewer.timers.halves[11][1], 0, 4096, apply);
    if (level != -1) {
        if (viewer.timers.words[11] == 0) {
            viewer.status_flags &= ~STATUS_ACID_WARD;
        }
    }
    level = player_step_status_timer(&viewer.timers.halves[12][0], &viewer.timers.halves[12][1], 0, 4096, apply);
    if (level != -1) {
        if (viewer.timers.words[12] == 0) {
            viewer.status_flags &= ~0x800;
        }
    }
}

ADDRESS(0x8003c95c, 0x188)
void area_load_set_blocking(int r, int g, int b, int arg3, int arg4, int arg5)
{
    (void)arg5;
    cd_wait_idle();
    do {
        cd_wait_frame();
        area_load_update();
    } while (area_state.loading != 0);
    area_state.loaded_area = AREA_NONE;
    area_state.loaded_world = AREA_NONE;
    area_state.loaded_images = AREA_NONE;
    area_state.loaded_sound_bank = AREA_NONE;
    area_state.unk8 = AREA_NONE;
    area_request_load(r, g, b, AREA_KEEP, AREA_KEEP, 127, 127, 127, 0, 0, 0);
    do {
        cd_wait_frame();
        area_load_update();
    } while (area_state.loading != 0);
    cd_wait_idle();
    VSync(2);
    player_reset_motion();
    lighting_load_defaults();
    fade_reset();
    lighting_build_matrices();
    fade_run_frames(130, 4096, 4096, 0);
    cd_wait_idle();
    area_state.entry_fade_start = cd_state.vsync_count;
    area_request_load(AREA_KEEP, AREA_KEEP, AREA_KEEP, arg3, arg4, 127, 127, 127, 0, 0, 0);
    lighting_clear_requests();
}
