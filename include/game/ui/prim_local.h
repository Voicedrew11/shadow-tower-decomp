/*
 * ST.EXE's packet primitive macros, private to object st.render
 * (src/units/st/render.c): src/game/ui/hud.c, text.c and ui_draw.c and
 * src/game/menu/equip_info_draw.c take their primitives with them.
 */
#ifndef ST_PRIM_LOCAL_H
#define ST_PRIM_LOCAL_H

/*
 * Takes the next primitive from the current packet buffer, or returns.
 * A statement sequence, not a do-while block: the block changes retail's
 * code.
 */
#define NEW_PRIM(buf, p, type)            \
    (buf) = world_state.packet;           \
    (p) = (type *)(buf)->cur;             \
    if ((buf)->end < (u_long *)((p) + 1)) \
        return;                           \
    (buf)->cur = (u_long *)((p) + 1);     \
    world_state.prim_alloc_count++

/*
 * NEW_PRIM with the end of the new primitive kept in the caller's `next`:
 * a function that takes a primitive in two branches uses one variable for
 * both.
 */
#define NEW_PRIM_NEXT(buf, p, next, type) \
    (buf) = world_state.packet;           \
    (p) = (type *)(buf)->cur;             \
    (next) = (u_long *)((p) + 1);         \
    if ((buf)->end < (next))              \
        return;                           \
    (buf)->cur = (next);                  \
    world_state.prim_alloc_count++

#endif
