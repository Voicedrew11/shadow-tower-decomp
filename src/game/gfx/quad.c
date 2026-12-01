/*
 * Screen-space textured quads: one drawn at once from the frame's work area,
 * one added to the current ordering table. OPAQUE is also used by fade.c.
 * Part of ST.EXE object st.render (src/units/st/render.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <psyq/libc.h>
#include <st/data.h>
#include <st/gfx.h>
#include <LIBETC.H>
#include <INLINE_C.H>
#include <st/memory.h>
#include <st/cd.h>
#include <st/scratch.h>
#include <st/funcs.h>
#include <st/anim.h>
#include <st/mesh.h>
#include <st/light.h>
#include <st/vis.h>
#include <RAND.H>
#include <kf/lib/null.h>
#include <LIBCD.H>
#include <st/tim.h>
#include <GTEMAC.H>
#include <LIBSND.H>
#include <st/bank.h>
#include <LIBSPU.H>
#include <st/menu.h>
#include <st/objects.h>
#include <st/effect.h>
#include <st/hud.h>
#include <st/text.h>

/* The semi-transparency argument that leaves a quad opaque. */
#define OPAQUE 255

/* Builds a textured quad in the current frame's work area and draws it at once. */
ADDRESS(0x80020ea8, 0x124)
void quad_draw_now(int x0, int y0, int x1, int y1, u8 u, u8 v, u8 w, u8 h,
                   u8 semi, u16 tpage, u16 clut, u8 r, u8 g, u8 b)
{
    POLY_FT4 *p;

    if (world_state.frame >= 2)
        p = (POLY_FT4 *)world_state.packet_base + 4;
    else
        p = (POLY_FT4 *)world_state.packet_base + world_state.frame * 4;
    setRGB0(p, r, g, b);
    p->tpage = tpage;
    p->clut = clut;
    setUV4(p, u, v, u + w, v, u, v + h, u + w, v + h);
    p->x0 = p->x2 = x0;
    p->x1 = p->x3 = x1;
    p->y0 = p->y1 = y0;
    p->y2 = p->y3 = y1;
    setPolyFT4(p);
    if (semi != OPAQUE)
        setSemiTrans(p, 1);
    DrawPrim(p);
}

/* Allocates a textured quad from the primitive buffer and links it to the OT. */
ADDRESS(0x80020fcc, 0x128)
void quad_add(int x0, int y0, int x1, int y1, int u, int v, int w, int h,
                   u8 semi, int tpage, int clut, int r, int g, int b)
{
    POLY_FT4 *p;

    p = (POLY_FT4 *)world_state.packet->cur;
    world_state.packet->cur = (u_long *)(p + 1);
    setRGB0(p, r, g, b);
    p->tpage = tpage;
    p->clut = clut;
    setUV4(p, u, v, u + w, v, u, v + h, u + w, v + h);
    p->x0 = p->x2 = x0;
    p->x1 = p->x3 = x1;
    p->y0 = p->y1 = y0;
    p->y2 = p->y3 = y1;
    setPolyFT4(p);
    if (semi != OPAQUE)
        setSemiTrans(p, 1);
    addPrim(world_state.ot_cur, p);
}
