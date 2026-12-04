/*
 * ST.EXE creatures (table A entries, game/world/vis.h): spawning, scripts,
 * animation steps, movement, damage and drops (src/game/creature/).
 */
#ifndef ST_CREATURE_H
#define ST_CREATURE_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/world/vis.h>

/* src/game/creature/creature.c */
/* VS.EXE has its own port under this name, with another signature; VS units define VS_EXE. */
#ifndef VS_EXE
void effect_random_offset(SVECTOR *off, VECTOR *out, VECTOR *base, int arg3, short height, short up);
#endif
void creature_return_home(Creature *e);
void creature_reset_facing(Creature *e);
void creature_copy_type_stats(Creature *e);
void creature_reset_for_spawn(Creature *e);
void creature_despawn(Creature *e);
void creature_spawn(Creature *e, CreatureType *r);
void creature_spawn_by_index(u16 i);
void creatures_clear(void);
void creature_set_script(Creature *e, CreatureScript *p);
int creature_score_script(CreatureScript *p, int arg);
void creature_pick_script(int arg);
void creature_pick_script_by_distance(void);
CreatureScript *creature_type_find_script(CreatureType *r, u8 id);
void creature_set_script_by_id(Creature *e, u8 id);
void creature_end_script(void);
void creature_set_anim(u8 v);
void creature_update_spawn(void);
int func_8004b5d8(int a, int b, int c);
struct Creature *creature_find_in_cone(VECTOR *pos, short yaw, short pitch, int range, int arg4, int arg5, int *dist,
                   int arg7);
int vector_point_segment_distance(int x, int y, int z, int r, VECTOR *a, VECTOR *b, int extra);
int creature_find_in_reach(CollisionRequest *req, int arg1);
int creature_find_touching(CollisionState *req);
void creature_set_current(Creature *e);
void creature_anim_step_wrap(Creature *e, short step);
void creature_anim_step_clamp(Creature *e, short step);
int creature_anim_passed_frame(Creature *e, u16 v);
void creature_move(Creature *e);
void creature_move_vertical(void);
int creature_vertex_offset(Creature *e, int index, VECTOR *out);
VECTOR *creature_get_position(Creature *e, VECTOR *out);
void effect_jitter_offset(SVECTOR *off, VECTOR *out, VECTOR *base);
int creature_aim_shot(Creature *e, VECTOR *pos, int speed, VECTOR *target, SVECTOR *dir, SVECTOR *out,
                  int pitch, int turn, int n);

/* src/game/creature/creature_damage.c */
int creature_sound_note(Creature *e);
void creature_play_script_sound(Creature *e);
void func_8004d7fc(void);
void creature_drop_item(Creature *e, int id);
void creature_roll_drops(Creature *e);
void creature_award_kill_bonuses(Creature *e);
int creature_test_player_aim(Creature *e, short reach);
int creature_calc_damage(Creature *e, int arg, u16 *levels);

/* src/game/creature/creature_object.c */
AreaObject *creature_alloc_object(Creature *e, int id);

/* src/game/creature/creatures.c */
int creature_take_damage(Creature *e, int kind, int power, u16 *levels, int crit);
void creatures_bind_previous_zone(void);
void creatures_update(void);
void creature_types_link_scripts(void);
void creatures_load(CreatureFileEntry *src);

#endif
