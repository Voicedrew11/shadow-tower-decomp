/*
 * ST.EXE area objects (table B entries, game/world/vis.h): loading, the
 * per-frame update, keys, child parts and pose interpolation
 * (src/game/object/).
 */
#ifndef ST_OBJECT_H
#define ST_OBJECT_H

#include <kf/lib/types.h>
#include <kf/lib/bool.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/world/vis.h>

/* src/game/object/object.c */
int object_find_in_reach(CollisionRequest *req);
int object_find_usable(int i, CollisionState *req);
void object_start_kind(AreaObject *e, int kind);
AreaObject *object_alloc(int start, int n, int now);
void objects_toggle_by_link_id(int key);
int object_try_key(AreaObject *e, int id);
void objects_try_key(int key);
void func_8004fc84(void);
KfBool player_in_cell_rect(int x, int z, int w, int d, int arg4);
KfBool player_in_centred_rect(int x, int z, int w, int d, int arg4);
int object_move_child(AreaObject *src, AreaObject *e, SVECTOR *from, SVECTOR *to, int fade, int steps);
void fade_run_frames(int arg0, int arg1, int arg2, int arg3);
void world_shift_position(int dx, int dy, int dz);
AreaObject *object_spawn_part(AreaObject *src, int kind, int state, int arg3, int size, int angle, int ox,
                     int oy, int oz);
void object_spawn_side_parts(AreaObject *e, int arg);
void object_spawn_forward_parts(AreaObject *e, int arg);
void object_spawn_side_parts_alt(AreaObject *e, int arg);

/* src/game/object/object_init.c */
void object_play_sound(AreaObject *e, int sound);
void objects_clear(void);
void object_reset(AreaObject *e);
void ground_item_set_hidden(int index, int mode);

/* src/game/object/object_load.c */
void objects_load(u8 *src);

/* src/game/object/objects_update.c */
void objects_update(void);

/* src/game/object/object_lerp.c */
void object_noop_0(void);
void object_noop_1(void);
void object_noop_2(void);
void object_noop_3(void);
void player_point_to_world(int x, int y, int z, int pitch, int yaw, int dy, int dz, VECTOR *out);
void object_lerp_pose(AreaObject *e, VECTOR *from, VECTOR *to, SVECTOR *rfrom, SVECTOR *rto, int t);
void object_lerp_position(AreaObject *e, VECTOR *from, VECTOR *to, int t);
void object_lerp_rotation(AreaObject *e, SVECTOR *rfrom, SVECTOR *rto, int t);

#endif
