/*
 * VS.EXE's packet primitive macro, private to object vs.ui
 * (src/units/vs/ui.c): src/versus/ui/text.c and ui_draw.c take their
 * primitives with it.
 */
#ifndef VS_PRIM_LOCAL_H
#define VS_PRIM_LOCAL_H

/*
 * Takes the next primitive from the current packet buffer, or returns once
 * the buffer has overflowed (the cursor is advanced first).
 */
#define NEW_PRIM(buf, p, type)                                       \
    (buf) = vs_gfx_state.packet;                                     \
    (p) = (type *)(buf)->cur;                                        \
    (buf)->cur = (u_long *)((p) + 1);                                \
    if (vs_gfx_state.packet->cur > vs_gfx_state.packet->end)         \
        return;                                                      \
    vs_gfx_state.prim_alloc_count++

#endif
