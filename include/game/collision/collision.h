/*
 * ST.EXE map collision (src/game/collision/): the vertex transform, the
 * triangle and quad tests and the collision query.
 */
#ifndef ST_COLLISION_H
#define ST_COLLISION_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/world/vis.h>

/* src/game/collision/collision.c */
void collision_transform_vertices(VECTOR *pos);
void collision_test_triangles(VECTOR *pos, int kind);
void collision_test_quads(VECTOR *pos, int kind);
int collision_test_map(CollisionState *req);

/* src/game/collision/collision_query.c */
void collision_locate_hit_body(VECTOR *pos);
int collision_query(CollisionState *req);

#endif
