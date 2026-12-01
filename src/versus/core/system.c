/*
 * System glue: decoding the two pads (held, newly pressed, repeat), clearing
 * pad input, the root counter 2 and vsync interrupt handlers, and the debug
 * display pan.
 * Part of VS.EXE object vs.main (src/units/vs/main.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <psyq/libc.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <LIBCD.H>
#include <LIBSPU.H>
#include <LIBSND.H>
#include <LIBSN.H>
#include <game/model/mesh.h>
#include <game/anim/anim.h>
#include <versus/core/data.h>
#include <versus/core/buffer.h>
#include <versus/core/pad.h>
#include <versus/core/scratch.h>
#include <versus/sound/sound.h>
#include <versus/core/funcs.h>
#include <INLINE_C.H>
#include <versus/menu/menu.h>
#include <versus/core/main.h>
#include <psyq/kernel.h>
#include <LIBPAD.H>
#include <LIBMCRD.H>
#include <game/core/data.h>

/* Decodes both pad buffers: held buttons, newly pressed ones, and a
 * repeat after 30 frames, then every 5. */
ADDRESS(0x800136e0, 0x13c)
void pad_update_buttons(void)
{
    if (pad_buffers[0].status == 0) {
        vs_pad_state.pads[0].held = ~pad_buffers[0].buttons;
        if (vs_pad_state.pads[0].held != vs_pad_state.pads[0].prev_held) {
            vs_pad_state.pads[0].repeat_timer = 30;
            vs_pad_state.pads[0].pressed |= vs_pad_state.pads[0].held & ~vs_pad_state.pads[0].prev_held;
            vs_pad_state.pads[0].pressed_repeat |= vs_pad_state.pads[0].held & ~vs_pad_state.pads[0].prev_held;
        } else if (vs_pad_state.pads[0].repeat_timer != 0) {
            if (--vs_pad_state.pads[0].repeat_timer == 0) {
                vs_pad_state.pads[0].repeat_timer = 5;
                vs_pad_state.pads[0].pressed_repeat |= vs_pad_state.pads[0].held;
            }
        }
    }
    if (pad_buffers[1].status == 0) {
        vs_pad_state.pads[1].held = ~pad_buffers[1].buttons;
        if (vs_pad_state.pads[1].held != vs_pad_state.pads[1].prev_held) {
            vs_pad_state.pads[1].repeat_timer = 30;
            vs_pad_state.pads[1].pressed |= vs_pad_state.pads[1].held & ~vs_pad_state.pads[1].prev_held;
            vs_pad_state.pads[1].pressed_repeat |= vs_pad_state.pads[1].held & ~vs_pad_state.pads[1].prev_held;
        } else if (vs_pad_state.pads[1].repeat_timer != 0) {
            if (--vs_pad_state.pads[1].repeat_timer == 0) {
                vs_pad_state.pads[1].repeat_timer = 5;
                vs_pad_state.pads[1].pressed_repeat |= vs_pad_state.pads[1].held;
            }
        }
    }
    vs_pad_state.pads[0].prev_held = vs_pad_state.pads[0].held;
    vs_pad_state.pads[1].prev_held = vs_pad_state.pads[1].held;
}

/* Clears both controller records. */
ADDRESS(0x8001381c, 0x2c)
void pad_clear_input(void)
{
    vs_pad_state.pads[1].pressed_repeat = 0;
    vs_pad_state.pads[0].pressed_repeat = 0;
    vs_pad_state.pads[1].pressed = 0;
    vs_pad_state.pads[0].pressed = 0;
    vs_pad_state.pads[1].prev_held = 0;
    vs_pad_state.pads[0].prev_held = 0;
    vs_pad_state.pads[1].held = 0;
    vs_pad_state.pads[0].held = 0;
}

/* A frame callback: counts. */
ADDRESS(0x80013848, 0x20)
void rcnt2_handler(void)
{
    vs_pad_state.rcnt2_count++;
}

/* A frame callback: counts and decodes the controllers. */
ADDRESS(0x80013868, 0x38)
void vsync_handler(void)
{
    vs_pad_state.vsync_count++;
    pad_update_buttons();
}

/* Controller 1's buttons as the debug adjust reads them: the buffer's
 * second halfword, a constant address (retail shares one %hi of
 * pad_buffers + 2 between the reads; a member access forms the buffer
 * address first). */
#define VS_PAD0_BUTTONS (((volatile s16 *)pad_buffers)[1])

/*
 * A debug display adjust: flips to the other frame, then until START is
 * pressed lets controller 1's d-pad move the display area 4 pixels a frame
 * (polling the host debugger each frame); restores the area afterwards.
 */
ADDRESS(0x800138a0, 0x24c)
void debug_pan_display(void)
{
    RECT saved;
    DRAWENV *draw;
    DISPENV *disp;
    int bits;

    vs_gfx_state.draw[0].isbg = 0;
    vs_gfx_state.draw[1].isbg = 0;
    vs_gfx_state.frame = vs_gfx_state.frame == 0;
    DrawSync(0);
    VSync(0);
    PutDispEnv(&vs_gfx_state.disp[vs_gfx_state.frame]);
    PutDrawEnv(&vs_gfx_state.draw[vs_gfx_state.frame]);
    disp = &vs_gfx_state.disp[vs_gfx_state.frame];
    draw = &vs_gfx_state.draw[vs_gfx_state.frame];
    saved = disp->disp;
    while (!(VS_PAD0_BUTTONS & 0x8))
        ;
    for (;;) {
        bits = ~VS_PAD0_BUTTONS;
        if (bits & 0x20)
            disp->disp.x += 4;
        if (bits & 0x80)
            disp->disp.x -= 4;
        if (bits & 0x10)
            disp->disp.y -= 4;
        if (bits & 0x40)
            disp->disp.y += 4;
        if (bits & 0x8)
            break;
        disp->disp.x &= 0x3ff;
        disp->disp.y &= 0x1ff;
        VSync(0);
        PutDispEnv(disp);
        PutDrawEnv(draw);
        pollhost();
    }
    while (!(VS_PAD0_BUTTONS & 0x8))
        ;
    disp->disp = saved;
    vs_gfx_state.draw[0].isbg = 1;
    vs_gfx_state.draw[1].isbg = 1;
}
