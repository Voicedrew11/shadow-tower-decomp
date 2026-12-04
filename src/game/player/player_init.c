/*
 * Player setup: the camera query, full recovery, the new-game reset and
 * player_init, stopping and resetting the motion, and the arc and range
 * distance queries. Ends with tim_load_images_at, a TIM loader retail links
 * here.
 * Part of ST.EXE object st.player (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <kf/lib/offsetof.h>
#include <sys/types.h>
#include <kf/lib/null.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <psyq/libc.h>
#include <game/anim/anim.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/player/player.h>
#include <game/gfx/tim.h>
#include <game/math/math.h>
#include <game/area/area_ids.h>
#include <kf/lib/countof.h>

/* The camera position and angles. */
ADDRESS(0x8003e734, 0x60)
void player_get_camera(VECTOR *pos, SVECTOR *rot) {
    pos->vx = viewer.position.vx;
    pos->vz = viewer.position.vz;
    pos->vy = viewer.position.vy + viewer.bob_offset + viewer.eye_height_adjust - 1600;
    rot->vx = viewer.rotation.vx;
    rot->vy = viewer.rotation.vy;
    rot->vz = viewer.rotation.vz;
}

/* Clears the status timers and restores the hit and magic points. */
ADDRESS(0x8003e794, 0xac)
void player_recover_all(void) {
    viewer.timers.halves[0][0] = viewer.timers.halves[0][1] = viewer.timers.halves[1][0] =
            viewer.timers.halves[1][1] = viewer.timers.halves[2][0] = viewer.timers.halves[2][1] =
                    viewer.timers.halves[3][0] = viewer.timers
                                                         .halves[3][1] = viewer.timers
                                                                                 .halves[4][0] =
                            viewer.timers.halves[4][1] = viewer.timers.halves[5][0] =
                                    viewer.timers.halves[5][1] = viewer.timers.halves[6][0] =
                                            viewer.timers.halves[6][1] = viewer.timers.halves
                                                                                 [7]
                                                                                 [0] =
                                                    viewer.timers.halves
                                                            [7]
                                                            [1] = viewer.timers.halves
                                                                          [8]
                                                                          [0] = viewer.timers
                                                                                        .halves[8][1] =
                                                            viewer.timers.halves
                                                                    [9]
                                                                    [0] = viewer.timers.halves
                                                                                  [9]
                                                                                  [1] = viewer.timers
                                                                                                .halves[10][0] =
                                                                    viewer.timers.halves
                                                                            [10]
                                                                            [1] = viewer.timers.halves
                                                                                          [11][0] =
                                                                            viewer.timers.halves
                                                                                    [11]
                                                                                    [1] = viewer.timers
                                                                                                  .halves[12]
                                                                                                         [0] =
                                                                                    viewer.timers.halves
                                                                                            [12]
                                                                                            [1] = 0;
    viewer.fall_death = 0;
    viewer.hp = viewer.hud_hp = viewer.max_hp;
    viewer.mp = viewer.hud_mp = viewer.max_mp;
    viewer.status_flags = 0;
    player_reset_state();
}

ADDRESS(0x8003e840, 0x34)
void hud_clear_damage_numbers(void) {
    int i;

    for (i = 0; i < ARRAY_COUNT(viewer.damage_numbers); i++) {
        viewer.damage_number_timers[i] = 0;
        viewer.damage_numbers[i] = 0;
    }
}

/* Resets the player for a new game. */
ADDRESS(0x8003e874, 0x1ac)
void player_reset_new_game(void) {
    player_reset_stats();
    viewer.footstep_timer = 2048;
    viewer.play_seconds = 0;
    viewer.red_fade = viewer.red_fade_step = viewer.yellow_fade = viewer.yellow_fade_step = 0;
    viewer.hud_redraw = 2;
    viewer.quick_item_index = 0;
    viewer.unk1E4 = 0;
    viewer.motion_stopped = 0;
    viewer.shield_wear = viewer.armour_wear = viewer.weapon_wear = 0;
    viewer.magic_defs[0] = viewer.magic_defs[1] = 0;
    player_load_magic(0xffff, 0);
    player_load_magic(0xffff, 1);
    viewer.slot_model_info[0] = viewer.slot_model_info[1] = viewer.slot_model_info[2] =
            viewer.slot_model_info[3] = 0;
    player_load_equipment_model(0xffff, 0, 0);
    player_load_equipment_model(0xffff, 1, 0);
    player_load_equipment_model(0xffff, 2, 0);
    player_load_equipment_model(0xffff, 3, 0);
    viewer.slot_sounds[0] = 24;
    viewer.slot_sounds[1] = 25;
    viewer.slot_sounds[2] = 26;
    viewer.slot_sounds[3] = 27;
    viewer.equipment[EQUIP_SLOT_RIGHT_HAND] = 0;
    player_load_equipment_model(0, 0, 0);
    item_counts_clear();
    viewer.items_found = 0;
    viewer.play_frames = 0;
    viewer.play_seconds = 0;
    viewer.creatures_killed = 0;
    player_recalc_stats();
    viewer.view_rot.vx = 0;
    viewer.view_rot.vy = 3072;
    viewer.view_rot.vz = 0;
    viewer.position.vx = 249856;
    viewer.position.vy = 263616;
    viewer.position.vz = 258048;
    viewer.push_x = viewer.push_y = viewer.push_z = 0;
    player_recover_all();
    equip_load_item_slot_pictures();
    viewer.save_point.x = 61;
    viewer.save_point.y = 64;
    viewer.save_point.z = 63;
    viewer.save_point.area = AREA_SHADOW_TOWER_START;
    viewer.save_point.dx = 0;
    viewer.save_point.dy = 1472;
    viewer.save_point.dz = 0;
    viewer.save_point.yaw = 3072;
    hud_clear_damage_numbers();
}

ADDRESS(0x8003ea20, 0xb0)
void player_init(void) {
    viewer.magic_buffers[0] = magic_model_buffers[0];
    viewer.magic_buffers[1] = magic_model_buffers[1];
    viewer.slot_model_files[0] = (StAnimFile *)equipment_model_buffers[0];
    viewer.slot_model_files[1] = (StAnimFile *)equipment_model_buffers[1];
    viewer.slot_model_files[2] = (StAnimFile *)equipment_model_buffers[2];
    viewer.slot_model_files[3] = (StAnimFile *)equipment_model_buffers[3];
    player_reset_new_game();
    game_settings.sfx_volume = 63;
    game_settings.bgm_volume = 63;
    game_settings.show_status = 1;
    game_settings.walk_bob = 1;
    game_settings.subtitles = 1;
    game_settings.vibration = 1;
    game_settings.repeat_interval = 5;
    game_settings.repeat_delay = 30;
    game_settings.combo_window = 20;
    viewer.update_all_spawns = 0;
}

ADDRESS(0x8003ead0, 0x28)
void player_stop_motion(void) {
    viewer.walk_speed_max = 0;
    viewer.yaw_speed_max = 0;
    viewer.yaw_speed = 0;
    viewer.pitch_speed = 0;
    viewer.walk_speed = 0;
    viewer.motion_stopped = 1;
}

ADDRESS(0x8003eaf8, 0x3c)
void player_reset_motion(void) {
    viewer.frame_count = 0;
    viewer.update_all_spawns = 1;
    viewer.unk239 = 0;
    viewer.vertical_speed = 0;
    viewer.state = VIEWER_STATE_NORMAL;
    player_stop_motion();
}

/* player_distance_within's distance to `pos` (height ignored) when the viewer is
 * within `limit` of facing `angle`, else -1. */
ADDRESS(0x8003eb34, 0xc8)
int player_distance_in_arc(VECTOR *pos, int angle, int range, int limit) {
    int d;
    short a;

    d = player_distance_within(pos->vx, 0xffff, pos->vz, range, 0);
    if (d != -1) {
        a = (angle_from_xz(viewer.position.vx - pos->vx, viewer.position.vz - pos->vz) - angle) &
            0xfff;
        if (a > 2048) {
            a = 4096 - a;
        }

        if (a > limit) {
            d = -1;
        }
    }

    return d;
}

ADDRESS(0x8003ebfc, 0x50)
int player_distance_within(int x, int y, int z, int range, int kind) {
    return vector_distance_xz_within_rev((VECTOR *)&viewer.position.vx, x, y, z, range, 1000, kind);
}

ADDRESS(0x8003ec4c, 0x10)
void func_8003ec4c(volatile u8 *p) {
    p[16] = 1;
}

/* A TIM block header (TimBlock) read as its three words. */
typedef struct {
    u_long byte_count;
    u_long position;
    u_long dimensions;
} TimBlockWords;

typedef union {
    TimBlock header;
    TimBlockWords words;
} TimBlockView;

KF_RETAIL_LAYOUT(HeaderWordSize, sizeof(u_long) == 4);
KF_RETAIL_LAYOUT(HeaderSize, sizeof(TimBlock) == 12);
KF_LAYOUT(HeaderLengthAt0, offsetof(TimBlock, bnum) == 0);
KF_RETAIL_LAYOUT(HeaderRectAt4, offsetof(TimBlock, x) == 4);
KF_RETAIL_LAYOUT(HeaderWordsSize, sizeof(TimBlockWords) == 12);
KF_RETAIL_LAYOUT(HeaderPositionAt4, offsetof(TimBlockWords, position) == 4);
KF_RETAIL_LAYOUT(HeaderDimensionsAt8, offsetof(TimBlockWords, dimensions) == 8);
KF_RETAIL_LAYOUT(HeaderUnionSize, sizeof(TimBlockView) == 12);

/*
 * Uploads the TIM images in `data` (until a block without the TIM id): each
 * CLUT block at `clut` and each pixel block at `pix`, offset from the
 * TIM's own position unless `absolute`.
 */
ADDRESS(0x8003ec5c, 0x1dc)
void tim_load_images_at(u_long *data, DVECTOR *pix, DVECTOR *clut, int absolute) {
    TimBlockView block;
    RECT rect;
    DVECTOR zero_clut;
    DVECTOR zero_pix;
    DVECTOR *cp;
    DVECTOR *pp;
    u_long *p;
    u_long position_word;
    u_long length_word;
    u_long dimensions_word;

    memset(&zero_clut, 0, sizeof(zero_clut));
    memset(&zero_pix, 0, sizeof(zero_pix));
    cp = &zero_clut;
    pp = &zero_pix;
    if (clut) {
        cp = clut;
    }

    p = data;
    if (pix) {
        pp = pix;
    }

next:
    if (*p++ == 16) {
        if (*p++ & 8) {
            position_word = p[1];
            length_word = p[0];
            block.words.position = position_word;
            dimensions_word = p[2];
            p += 3;
            block.words.byte_count = length_word;
            block.words.dimensions = dimensions_word;
            if (!absolute) {
                rect.x = block.header.x + cp->vx;
                rect.y = block.header.y + cp->vy;
            } else {
                rect.x = cp->vx;
                rect.y = cp->vy;
            }

            rect.w = block.header.w;
            rect.h = block.header.h;
            LoadImage(&rect, p);
            p = (u_long *)((u8 *)p + (block.header.bnum - 12));
        }

        position_word = p[1];
        length_word = p[0];
        block.words.position = position_word;
        dimensions_word = p[2];
        p += 3;
        block.words.byte_count = length_word;
        block.words.dimensions = dimensions_word;
        if (!absolute) {
            rect.x = block.header.x + pp->vx;
            rect.y = block.header.y + pp->vy;
        } else {
            rect.x = pp->vx;
            rect.y = pp->vy;
        }

        rect.w = block.header.w;
        rect.h = block.header.h;
        LoadImage(&rect, p);
        p = (u_long *)((u8 *)p + (block.header.bnum - 12));
        goto next;
    }
}
