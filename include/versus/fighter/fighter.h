/*
 * VS.EXE fighter control, damage, hit tests and drawing (src/versus/fighter/).
 * The fighter records are versus/core/data.h's.
 */
#ifndef VS_FIGHTER_H
#define VS_FIGHTER_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <versus/core/data.h>

/* src/versus/fighter/fighter_control.c */
void fighter_update(int id);
void fighter_walk_reversible(VsFighter *f, s16 from, s16 to);
void fighter_walk_back_anim(VsFighter *f, s16 from, s16 to);
void fighter_slide(VsFighter *f);
void fighter_walk_with_start(VsFighter *f, s16 from, s16 to);
void fighter_walk_start_back_anim(VsFighter *f, s16 from, s16 to);

/* src/versus/fighter/fighter_damage.c */
void fighter_apply_hit(int id, VsHit *hit);
int fighter_is_out_of_bounds(int id);
void fighter_apply_attack_hit(int id_arg, int attack_arg);

/* src/versus/fighter/fighter_draw_skeletal.c */
void fighter_draw_skeletal(void);
void model_draw_list(void);

/* src/versus/fighter/fighter_push.c */
int fighters_push_apart(void);

/* src/versus/fighter/fighter_shadow.c */
void fighter_draw_shadow(int n, int scale);

/* src/versus/fighter/fighter_vertex_anim.c */
void fighter_draw_vertex_anim(void);

/* src/versus/fighter/guard_flash.c */
void fighter_draw_guard_flash(int n);

/* src/versus/fighter/fighter_hit_test.c */
int fighter_hit_test(int n, int reach_arg, int arc_arg);

#endif
