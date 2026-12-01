/*
 * Screen fades: quad_add_at_depth (a textured quad at a chosen ordering table
 * depth), the area entry fade, and the two fade channels, drawn additive and
 * subtractive and fed by fade_add_color. Uses OPAQUE from
 * <game/gfx/quad_local.h>.
 * Part of ST.EXE object st.render (src/units/st/render.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <psyq/libc.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <LIBETC.H>
#include <INLINE_C.H>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/scratch.h>
#include <game/core/funcs.h>
#include <game/anim/anim.h>
#include <game/model/mesh.h>
#include <game/world/lighting.h>
#include <game/world/vis.h>
#include <RAND.H>
#include <kf/lib/null.h>
#include <LIBCD.H>
#include <game/gfx/tim.h>
#include <GTEMAC.H>
#include <LIBSND.H>
#include <game/model/model_load.h>
#include <LIBSPU.H>
#include <game/menu/menu.h>
#include <game/world/world_objects.h>
#include <game/effect/effect.h>
#include <game/ui/hud.h>
#include <game/ui/text.h>
#include <game/gfx/quad_local.h>

/*
 * Allocates a textured quad, when the buffer has room, and adds it to OT
 * entry `depth`. An old-style definition: the narrow parameters arrive as
 * ints that the body loads whole and stores narrow, which a prototype would
 * not produce; callers outside this object need the promoted prototype.
 */
ADDRESS(0x80021518, 0x13c)
void quad_add_at_depth(x0, y0, x1, y1, u, v, w, h, semi, tpage, clut, r, g, b, depth)
int x0, y0, x1, y1;
u8 u, v, w, h;
u8 semi;
u16 tpage, clut;
u8 r, g, b;
int depth;
{
    StPacketBuffer *buffer = world_state.packet;
    POLY_FT4 *p = (POLY_FT4 *)buffer->cur;

    if ((u_long *)(p + 1) <= buffer->end) {
        buffer->cur = (u_long *)(p + 1);
        world_state.prim_alloc_count++;
        setRGB0(p, r, g, b);
        p->tpage = tpage;
        p->clut = clut;
        setUV4(p, u, v, u + w, v, u, v + h, u + w, v + h);
        p->x0 = p->x2 = x0;
        p->x1 = p->x3 = x1;
        p->y0 = p->y1 = y0;
        p->y2 = p->y3 = y1;
        SetPolyFT4(p);
        if (semi != OPAQUE)
            SetSemiTrans(p, 1);
        AddPrim(world_state.ot_cur + depth, p);
        world_state.prim_count++;
    }
}

/*
 * Fades the screen in from black over 120 ticks after area_state.entry_fade_start is
 * set, then out.
 */
ADDRESS(0x80021654, 0x1c8)
void area_draw_entry_fade(void)
{
    int elapsed = cd_state.vsync_count - area_state.entry_fade_start;
    int early;

    if (area_state.loading == 0 && area_state.entry_fade_start == -1)
        return;
    if ((s16)area_state.load_step < 2) {
        area_state.entry_fade_start = cd_state.vsync_count;
        return;
    }
    if (elapsed < 120) {
        u8 level = elapsed * 2;

        quad_add_at_depth(0, 0, 320, 240, 0, 224, 15, 15, 1, getTPage(0, 2, 896, 256),
                      getClut(560, 496), level, level, level, 0);
        return;
    }
    early = elapsed < 240;
    if (early || area_state.loading != 0) {
        u8 level = (elapsed - 120) * 2;

        quad_add_at_depth(32, 0, 288, 256, 0, 0, 255, 255, 1, getTPage(0, 1, 960, 256),
                      getClut(560, 495), level, level, level, 0);
        if (!early)
            area_state.entry_fade_start = cd_state.vsync_count - 240;
    } else if (elapsed < 360) {
        u8 level = (360 - elapsed) * 2;

        quad_add_at_depth(32, 0, 288, 256, 0, 0, 255, 255, 1, getTPage(0, 1, 960, 256),
                      getClut(560, 495), level, level, level, 0);
    } else {
        area_state.entry_fade_start = -1;
    }
}

/* Draws and clears fade channel 0. */
ADDRESS(0x8002181c, 0xbc)
void fade_draw_additive(void)
{
    if (world_state.fade.active[0]) {
        quad_add_at_depth(0, 0, 320, 240, 0, 224, 15, 15, 1,
                      getTPage(0, world_state.fade.mode[0], 896, 256), getClut(560, 496),
                      (u8)world_state.fade.r[0], (u8)world_state.fade.g[0],
                      (u8)world_state.fade.b[0], 0);
        world_state.fade.b[0] = 0;
        world_state.fade.g[0] = 0;
        world_state.fade.r[0] = 0;
        world_state.fade.active[0] = 0;
    }
}

/* Draws and clears fade channel 1. */
ADDRESS(0x800218d8, 0xbc)
void fade_draw_subtractive(void)
{
    if (world_state.fade.active[1]) {
        quad_add_at_depth(0, 0, 320, 240, 0, 224, 15, 15, 1,
                      getTPage(0, world_state.fade.mode[1], 896, 256), getClut(560, 496),
                      (u8)world_state.fade.r[1], (u8)world_state.fade.g[1],
                      (u8)world_state.fade.b[1], 0);
        world_state.fade.b[1] = 0;
        world_state.fade.g[1] = 0;
        world_state.fade.r[1] = 0;
        world_state.fade.active[1] = 0;
    }
}

/* Adds a colour scaled by scale/4096 to the fade channel of `mode`. */
ADDRESS(0x80021994, 0x130)
void fade_add_color(int r, int g, int b, int scale, int mode)
{
    switch (mode) {
    case 1:
    case 3:
        world_state.fade.active[0]++;
        world_state.fade.mode[0] = mode;
        world_state.fade.r[0] += (r * scale) >> 12;
        world_state.fade.g[0] += (g * scale) >> 12;
        world_state.fade.b[0] += (b * scale) >> 12;
        break;
    case 2:
        world_state.fade.active[1]++;
        world_state.fade.mode[1] = mode;
        world_state.fade.r[1] += (r * scale) >> 12;
        world_state.fade.g[1] += (g * scale) >> 12;
        world_state.fade.b[1] += (b * scale) >> 12;
        break;
    }
}
