/*
 * ST.EXE player state functions (st.player's sources in src/game/player/): the
 * viewer block's hit points, status timers, equipment bonuses and
 * durability, damage and its screen shake, the equipment model and item
 * slots, and the equipment effects. The viewer block itself is game/core/data.h's
 * Viewer. Address-derived names stay until behaviour is proven. The held
 * items and magic follow in the same unit; the prototypes are grouped by
 * source file.
 */
#ifndef ST_PLAYER_H
#define ST_PLAYER_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/world/vis.h>

/* Clamps the hit points to their maximum. */
#define PLAYER_CLAMP_HP()                                                      \
    if (viewer.max_hp < viewer.hp) {                                           \
        viewer.hp = viewer.max_hp;                                             \
    }

/* src/game/player/player_status.c: death, submersion, status timers */
void player_kill(int unused);
void player_check_fall_death(void);
void player_update_submersion(void);
int player_distance_within_wide(int x, int y, int z, int range, int kind);
void player_reset_state(void);
short player_step_status_timer(short *level, short *peak, int ramp, int max, int apply);
void area_load_set_blocking(int r, int g, int b, int arg3, int arg4, int arg5);

/* src/game/player/player_equipment.c: stats, equipment bonuses, wear */
void player_reset_stats(void);
void player_sum_equipment_bonuses(void);
void player_add_hp(int delta);
void player_add_mp(int delta);
void player_check_item_durability(int id);
void player_update_durability_warning(void);
void player_wear_item(int amount, u16 *slot);
void player_wear_armour(int damage, u16 flags);

/* src/game/player/player_damage.c */
void player_update_shake(void);
void player_take_damage(int damage, int flags, long *from);
void player_hit_in_radius(u16 *damage, u16 effect, long *pos, int min, int range, int kind);

/* src/game/player/player_init.c */
void player_recover_all(void);
void hud_clear_damage_numbers(void);
void player_reset_new_game(void);
void player_init(void);
void player_stop_motion(void);
int player_distance_within(int x, int y, int z, int range, int kind);
void func_8003ec4c(volatile u8 *p);

/* src/game/player/player_hands.c: held items and magic */
void player_start_hand_action(u8 value, u8 slot);
void player_start_cast(u8 unused, u8 slot);
int player_get_launch_vector(int length, VECTOR *pos, SVECTOR *dir, SVECTOR *rot, int slot);

/* src/game/player/player_hands.c (0x8003f910); called with two arguments. */
void player_fire_magic_shot(int kind, int slot, ...);

/* src/game/player/player_hands.c */
void player_update_cast(u8 hand);
void player_cast_magic(u8 magic, u8 hand);

/* src/game/player/player_update.c: hand swaps, hurt state */
void player_swap_hand_items(u8 a, u8 b);
void player_enter_hurt_state(SVECTOR *a, SVECTOR *b, s16 c, int d);

/* src/game/player/player_damage.c */
void player_hit(u16 *damage, u16 scale, u16 effect, long *from);

/* src/game/player/player_equipment.c */
void player_recalc_stats(void);

/* src/game/player/player_hands.c */
void player_load_magic(u16 id, u8 slot);
void player_load_equipment_model(u16 id, u8 slot, u8 reload);
void player_update_hand_action(u8 hand);

/* src/game/player/player_init.c */
/* VS.EXE has its own port under this name, with another signature; VS units define VS_EXE. */
#ifndef VS_EXE
void tim_load_images_at(u_long *data, DVECTOR *pix, DVECTOR *clut, int absolute);
#endif
void player_get_camera(VECTOR *a, SVECTOR *b);
void player_reset_motion(void);
int player_distance_in_arc(VECTOR *pos, int yaw, int range, int arg3);

/* src/game/player/player_status.c */
int player_distance_in_reach(CollisionState *t);
void player_reload_equipment(void);
void player_update_status(int apply);

/* src/game/player/player_update.c */
void player_enter_normal_state(void);
void player_enter_frozen_state(void);
void anim_free_all_for_menu(void);
void player_update(void);
void player_update_hands(void);
void player_handle_examine(void);

/* src/game/player/player_warp.c */
void player_warp(StWarp *to, int keep);
void player_warp_to_save_point(void);
void player_warp_back(void);

/* src/game/player/player_motion.c */
void player_move(int angle, int speed);
void player_update_motion(void);
void player_update_look(void);
void player_update_walk(void);

#endif
