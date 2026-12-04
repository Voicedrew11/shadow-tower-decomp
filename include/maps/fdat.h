#ifndef ST_FDAT_H
#define ST_FDAT_H

/*
 * The FDAT.T map code overlays: ST.EXE loads one entry at 0x801eb560 (the
 * end of its bss) and calls through the handler table at its first byte.
 * Every overlay starts with the same 21 functions (src/maps/common/creature_commands.c),
 * spelled with their FDAT_002.BIN addresses; its own handlers follow.
 */
#include <kf/lib/types.h>
#include <kf/lib/bool.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/world/vis.h>
#include <maps/fdat_header.h>


/* src/maps/common/creature_commands.c */
void creature_clear_contact_hit(Creature *e);
void creature_start_script(Creature *e, int id);
void creature_turn_toward(short angle, int step);
void creature_set_velocity(short angle, int speed);
void creature_steer_height(int y, int step);
int creature_random_note(Creature *e);
void creature_emit_script_sound(Creature *e);
void creature_update_script_sound(Creature *e);
void creature_hit_player(Creature *e, CreatureScript *s);
void creature_spawn_attack_hits(Creature *e, CreatureScript *s);
void creature_run_script_command(Creature *e);
void creature_choose_action(void);
int creature_pick_weighted_script(void);
int creature_step_hurt_timer(Creature *e);
void creature_fade_out_despawn(Creature *e);
void player_glide_to_pose(VECTOR *pos, SVECTOR *rot);
void player_turn_to_creature(Creature *e);
void creature_finish_fade_in(Creature *e);
void creature_force_talk(Creature *e, int fixed, int arg2);
void creature_spawn_now(Creature *e);
void map_hook_none(void);

/* The map handlers several overlays share (src/maps/common/creature_pick_move.c
 * and creature_step_script.c), claimed at FDAT_002.BIN's addresses. */
void creature_pick_move(void);
void creature_step_script(void);

/*
 * The handlers several overlays define, each its own with this type
 * (src/maps/NNN_name/; each overlay's header.c puts them in its handler
 * table). An overlay's other functions are in its maps/fdat_NNN.h.
 */
void map_restore_progress(void);
void map_update_events(void);
void map_step_creature(void);
void map_pick_creature_move(void);
void map_talk_on_player_death(void);
void map_hand_over_item(void);
void map_object_hook_none(void);
void map_use_item_on_object(short id);
void map_use_item_on_creature(short id);
/* The four shops' (src/maps/442_shop_buy/ to 472_shop_repair/). */
void map_pick_shopkeeper_line(void);
void map_run_shop_visit(void);

/* src/maps/common/map_enter_shop.c */
void map_enter_shop(void);

#endif
