/*
 * Frame buffers: beginning a frame (packet and ordering-table swap), the flip,
 * drawing the ordering tables, ending a frame, and the VRAM clear.
 * VS.EXE object vs.frame.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <LIBCD.H>
#include <game/cd/cd.h>
#include <versus/core/data.h>
#include <versus/core/funcs.h>

/* The VRAM clear's RECT initializer: an 8-byte constant, so .sdata under -G8. */
SDATA(0x80063258, 0x8)

ADDRESS(0x8001d1b8, 0xe0)
void gfx_begin_frame(void)
{
    vs_gfx_state.frame = !vs_gfx_state.frame;
    vs_gfx_state.packet = &vs_gfx_state.packets[vs_gfx_state.frame];
    vs_gfx_state.packet->cur = vs_gfx_state.packet->start;
    vs_gfx_state.ot_cur = vs_gfx_state.ot[vs_gfx_state.frame];
    ClearOTagR(vs_gfx_state.ot_cur, VS_OT_LENGTH);
    vs_gfx_state.ot2_cur = vs_gfx_state.ot2[vs_gfx_state.frame];
    ClearOTagR(vs_gfx_state.ot2_cur, VS_OT2_LENGTH);
    vs_gfx_state.vertex_face_counts[0] = vs_gfx_state.vertex_face_counts[1] =
        vs_gfx_state.prim_count = vs_gfx_state.prim_alloc_count = 0;
    vs_gfx_state.div_prim_count = 0;
    vs_gfx_state.unk8330 = 0;
    vs_gfx_state.unk8338[0] = 0;
    vs_gfx_state.unk8338[1] = 0;
    vs_gfx_state.unk8338[2] = 0;
    vs_gfx_state.unk8338[3] = 0;
    vs_gfx_state.unk8338[4] = 0;
}

ADDRESS(0x8001d298, 0x90)
void gfx_flip(void)
{
    DrawSync(0);
    VSync(3);
    PutDispEnv(&vs_gfx_state.disp[vs_gfx_state.frame]);
    PutDrawEnv(&vs_gfx_state.draw[vs_gfx_state.frame]);
}

ADDRESS(0x8001d328, 0x4c)
void gfx_draw_ot(void)
{
    AddPrims(vs_gfx_state.ot_cur, &vs_gfx_state.ot2_cur[VS_OT2_LENGTH - 1],
             vs_gfx_state.ot2_cur);
    DrawOTag(&vs_gfx_state.ot_cur[VS_OT_LENGTH - 1]);
}

ADDRESS(0x8001d374, 0x28)
void gfx_end_frame(void)
{
    gfx_flip();
    gfx_draw_ot();
}

/* Clears the 640x480 VRAM area from the origin to black. */
ADDRESS(0x8001d39c, 0x54)
void clear_vram(void)
{
    RECT r = {0, 0, 640, 480};

    ClearImage(&r, 0, 0, 0);
}
