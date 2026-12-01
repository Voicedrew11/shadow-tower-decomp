/*
 * ST.EXE's world block drawers' macro, private to object st.render
 * (src/units/st/render.c): src/game/world/world_draw_near.c and
 * world_draw_far.c.
 */
#ifndef ST_WORLD_DRAW_LOCAL_H
#define ST_WORLD_DRAW_LOCAL_H

/* A transformed vertex of the current record's part. */
#define PART_VERTEX(sp, i) ((MeshVertex *)((u8 *)(sp)->vertex_out + (i)))

#endif
