/*
 * VRAM and TIM images: clear_vram and tim_load_images, which uploads a
 * buffer of packed TIM images. Two neighbours the object keeps here:
 * pause_screen_draw and placements_expand (the placement object records).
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

/* Clears the 640x480 VRAM area from the origin to black. */
ADDRESS(0x80031cfc, 0x54)
void clear_vram(void)
{
    RECT r = {0, 0, 640, 480};

    ClearImage(&r, 0, 0, 0);
}

ADDRESS(0x80031d50, 0x94)
void pause_screen_draw(void)
{
    gfx_begin_frame();
    gfx_flip();
    menu_draw_backdrop();
    quad_add_at_depth(120, 120, 200, 136, 0, 144, 80, 16, 255, 25, 32738, 96, 96, 96, 0);
    gfx_draw_ot();
}

/*
 * Copies 128 placement records into the table: the id, the flag bytes,
 * each coordinate as block * 4096 + offset and a random start below
 * unk3. An id of 0xffff marks an empty record.
 */
ADDRESS(0x80031de4, 0x118)
void placements_expand(StPlacement *src)
{
    PlacedObject *dst = placement_objects.objects;
    int i = 128;
    u16 id;

    while (i--) {
        id = src->id;
        if (id != 0xffff) {
            dst->model = id;
            dst->kind = src->kind | (src->turn << 6);
            dst->frame_count = src->frame_count;
            dst->frame_period = src->frame_period;
            dst->position.vx = (src->bx << 12) + src->x;
            dst->position.vy = (src->by << 12) + src->y;
            dst->position.vz = (src->bz << 12) + src->z;
            dst->frame = (rand() * dst->frame_count) >> 15;
        } else {
            dst->model = 0xffff;
        }
        dst++;
        src++;
    }
}

/*
 * Uploads the TIM images packed in `buf` (each its 8-byte header, an
 * optional CLUT block and the pixel block) and returns the bytes of the
 * complete images; it stops at the first truncated or inconsistent one.
 */
ADDRESS(0x80031efc, 0x15c)
int tim_load_images(u_long *buf, u_long size)
{
    u_char *p = (u_char *)buf;
    u_char *done = (u_char *)buf;

    for (;;) {
        TimHeader *tim;
        TimBlock *block;
        u_long *pixels;
        int bytes;

        if (size < p - (u_char *)buf + sizeof(TimHeader))
            break;
        tim = (TimHeader *)p;
        p += sizeof(TimHeader);
        if (tim->flag & 8) {
            u_long *clut;

            block = (TimBlock *)p;
            if (size < p - (u_char *)buf + sizeof(TimBlock))
                break;
            p += sizeof(TimBlock);
            bytes = block->w * block->h * 2;
            if (block->bnum != bytes + sizeof(TimBlock))
                break;
            if (size < p - (u_char *)buf + bytes)
                break;
            clut = (u_long *)p;
            p += bytes;
            VSync(0);
            LoadImage((RECT *)&block->x, clut);
        }
        block = (TimBlock *)p;
        if (size < p - (u_char *)buf + sizeof(TimBlock))
            break;
        p += sizeof(TimBlock);
        bytes = block->w * block->h * 2;
        if (block->bnum != bytes + sizeof(TimBlock))
            break;
        if (size < p - (u_char *)buf + bytes)
            break;
        pixels = (u_long *)p;
        p += bytes;
        VSync(0);
        LoadImage((RECT *)&block->x, pixels);
        done = p;
    }
    return done - (u_char *)buf;
}
