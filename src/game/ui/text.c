/*
 * Font glyphs, text strings, numbers and small arrows. Glyphs are textured
 * quads cut from the font pages in VRAM; the scratchpad's font mode picks the
 * 6x12 or 7x10 half-width cell layout. The text clip window statics are also
 * used by card_draw_file_list (save/card_screen_draw.c), and the NEW_PRIM
 * defined here (identical to hud.c's) by ui_draw.c and
 * menu/equip_info_draw.c.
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

/* Unreferenced: the halfword before the text clip window. */
DATA(0x800881b8, 0x2, ".sbss")
static s16 DAT_800881b8;
/* The text clip window. */
DATA(0x800881ba, 0x2, ".sbss")
static s16 text_clip_left;
DATA(0x800881bc, 0x2, ".sbss")
static s16 text_clip_right;
DATA(0x800881c0, 0x4, ".sbss")
static s32 text_clip_advance;
DATA(0x800881c4, 0x4, ".sbss")
static s32 text_clip_on;
DATA(0x800881c8, 0x4, ".sbss")
static s32 text_clip_dropped;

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

/* Draws glyph `c` at (x, y): half-width codes below the split, full-width
 * codes after it. */
ADDRESS(0x80026ecc, 0x460)
void ui_draw_glyph(u16 c, u16 x, u16 y, CVECTOR *color)
{
    StPacketBuffer *buf;
    POLY_FT4 *p;
    u_long *next;
    CVECTOR rgb;
    u16 half, cols, qw, qh, fw, ch;
    u16 split;
    int u, v;
    u16 q, r;
    int n;

    if (MENU_SCRATCH->font_mode == MENU_FONT_LOW_RES) {
        ch = 12;
        fw = ch;
        qh = fw;
        qw = fw;
        half = 6;
        cols = 21;
        split = 64;
    } else {
        half = 7;
        cols = 18;
        split = 4;
        qw = 12;
        qh = 10;
        fw = qw;
        ch = qh;
    }
    if (c < split) {
        r = c % (cols * 2);
        q = c / (cols * 2);
        u = r * half;
        v = ch * q;
        NEW_PRIM_NEXT(buf, p, next, POLY_FT4);
        setUV4(p, u, v, half + u, v, u, ch + v, half + u, ch + v);
        if (text_clip_on) {
            if (text_scroll_mode == 1)
                x -= text_scroll_list * (half + 1);
            else
                x -= DAT_800881a2 * (half + 1);
            text_clip_advance += half + 1;
            if (text_clip_right < x) {
                text_clip_dropped++;
                return;
            }
            if (x < text_clip_left)
                return;
        }
        p->x1 = p->x3 = x + half;
        p->x0 = p->x2 = x;
        p->y0 = p->y1 = y;
        p->y2 = p->y3 = y + qh;
        rgb = *color;
        rgb.r += 8;
        rgb.g += 8;
        rgb.b += 8;
    } else {
        n = c - split / 2;
        r = n % cols;
        q = n / cols;
        u = fw * r;
        v = ch * q;
        NEW_PRIM_NEXT(buf, p, next, POLY_FT4);
        setUV4(p, u, v, fw + u, v, u, ch + v, fw + u, ch + v);
        if (text_clip_on) {
            if (text_scroll_mode == 1)
                x -= text_scroll_list * (half + 1);
            else
                x -= DAT_800881a2 * (half + 1);
            text_clip_advance += fw;
            if (text_clip_right < x) {
                text_clip_dropped++;
                return;
            }
            if (x < text_clip_left)
                return;
        }
        p->x1 = p->x3 = x + qw;
        p->x0 = p->x2 = x;
        p->y0 = p->y1 = y;
        p->y2 = p->y3 = y + qh;
        rgb = *color;
        rgb.r += 8;
        rgb.g += 8;
        rgb.b += 8;
    }
    setRGB0(p, rgb.r, rgb.g, rgb.b);
    if (color->cd & 0x80) {
        p->tpage = GetTPage(0, color->cd & 3, 896, 256);
        p->clut = GetClut(560, 497);
    } else {
        p->tpage = GetTPage(0, color->cd & 3, 960, 256);
        p->clut = GetClut(560, 495);
    }
    setlen(p, 9);
    setcode(p, 0x2e);
    addPrim(world_state.ot_cur, p);
}

/* Draws a 0xffff-terminated glyph string; code 0 starts a new line. */
ADDRESS(0x8002732c, 0x114)
void ui_draw_text(u16 *s, u16 x, u16 y, CVECTOR *color)
{
    u16 left = x;
    u_int space = (color->cd & 0x7c) >> 2;
    int line;
    u_int split;
    u_int half;

    if (MENU_SCRATCH->font_mode == MENU_FONT_LOW_RES) {
        line = 14;
        split = 64;
    } else {
        space = 11;
        line = 10;
        split = 4;
    }
    half = space >> 1;
    while (*s != 0xffff) {
        if (*s == 0) {
            x = left;
            y += line;
            s++;
            s++;
        } else {
            ui_draw_glyph(*s, x, y, color);
            if (*s < split)
                x += half;
            else
                x += space;
            s++;
        }
    }
}

/* Draws a number with the proportional font: digit glyphs follow the
 * half-width codes. */
ADDRESS(0x80027440, 0x27c)
void ui_draw_number(u32 num, u16 x, u16 y, CVECTOR *color)
{
    u16 digit[8];
    int end;
    u8 leading = 1;
    u8 neg = 0;
    u16 width = color->cd >> 2;
    u16 base;
    u8 n;
    u32 sign;
    s16 value;
    int pow;
    u32 div;
    int i;

    if (ui_number_narrow)
        width -= 4;
    if (MENU_SCRATCH->font_mode == MENU_FONT_LOW_RES)
        base = 64;
    else
        base = 4;
    n = NUMBER_DIGITS(num);
    value = num;
    sign = num & NUMBER_SIGNED;
    end = -1;
    if ((s16)num < 0) {
        value = -num;
        neg = 1;
    }
    if (value == 0) {
        ui_draw_glyph(base, x + width * (n - 1), y, color);
        return;
    }
    pow = 1;
    i = n - 1;
    if (i != end) {
        do {
            pow *= 10;
        } while (--i != -1);
    }
    if (value < pow) {
        div = pow;
        i = n;
        while (i--) {
            div /= 10;
            digit[i] = value / div;
            value -= digit[i] * div;
        }
    } else {
        i = n;
        while (i--)
            digit[i] = 9;
    }
    if (neg)
        ui_draw_glyph(base + 13, x - width, y, color);
    else if (sign)
        ui_draw_glyph(base + 12, x - width, y, color);
    i = n;
    while (i--) {
        if (digit[i] != 0)
            leading = 0;
        if (!leading)
            ui_draw_glyph(base + digit[i], x + width * (n - i - 1), y, color);
    }
}

/* Draws a number with the fixed 7-pixel digit glyphs (codes 2-11). */
ADDRESS(0x800276bc, 0x244)
void ui_draw_number_fixed(u32 num, u16 x, u16 y, CVECTOR *color)
{
    u16 digit[8];
    u8 leading = 1;
    u8 neg = 0;
    u8 n = NUMBER_DIGITS(num);
    u16 width = 7;
    int end;
    u32 sign;
    s16 value;
    u32 pow;
    u32 div;
    int i;

    value = num;
    sign = num & NUMBER_SIGNED;
    end = -1;
    if ((s16)num < 0) {
        value = -num;
        neg = 1;
    }
    if (value == 0) {
        ui_draw_glyph(2, x + width * (n - 1), y, color);
        return;
    }
    pow = 1;
    i = n - 1;
    if (i != end) {
        do {
            pow *= 10;
        } while (--i != -1);
    }
    if (value < pow) {
        div = pow;
        i = n;
        while (i--) {
            div /= 10;
            digit[i] = value / div;
            value -= digit[i] * div;
        }
    } else {
        i = n;
        while (i--)
            digit[i] = 9;
    }
    if (neg)
        ui_draw_glyph(13, x - width, y, color);
    else if (sign)
        ui_draw_glyph(12, x - width, y, color);
    i = n;
    while (i--) {
        if (digit[i] != 0)
            leading = 0;
        if (!leading)
            ui_draw_glyph(digit[i] + 2, x + width * (n - i - 1), y, color);
    }
}

/* Draws a small arrow pointing along `dir` (0, 1024, 2048 or 3072) at
 * `pos`, over a copy offset by one pixel. Nothing calls it. */
ADDRESS(0x80027900, 0x418)
void ui_draw_small_arrow(DVECTOR *pos, CVECTOR *color, u16 dir)
{
    POLY_F3 *p;
    StPacketBuffer *buf;
    DR_TPAGE *t;
    short x0 = 0, x1 = 0, x2 = 0, y0 = 0, y1 = 0, y2 = 0;

    switch (dir) {
    case 0:
        x0 = pos->vx - 4;
        x1 = pos->vx + 4;
        x2 = x0;
        y0 = pos->vy - 8;
        y1 = pos->vy;
        y2 = y1 + 8;
        break;
    case 1024:
        x0 = pos->vx - 8;
        x1 = pos->vx;
        x2 = x1 + 8;
        y0 = pos->vy - 4;
        y1 = pos->vy + 4;
        y2 = y0;
        break;
    case 2048:
        x0 = pos->vx + 4;
        x1 = pos->vx - 4;
        x2 = x0;
        y0 = pos->vy - 8;
        y1 = pos->vy;
        y2 = y1 + 8;
        break;
    case 3072:
        x0 = pos->vx - 8;
        x1 = pos->vx;
        x2 = x1 + 8;
        y0 = pos->vy + 4;
        y1 = pos->vy - 4;
        y2 = y0;
        break;
    }
    NEW_PRIM(buf, p, POLY_F3);
    setlen(p, 4);
    setcode(p, 0x22);
    setXY3(p, x0, y0, x1, y1, x2, y2);
    setRGB0(p, color->r, color->g, color->b);
    addPrim(&world_state.ot_cur[1], p);
    NEW_PRIM(buf, t, DR_TPAGE);
    SetDrawTPage(t, 0, 1, GetTPage(0, 3, 0, 0));
    addPrim(&world_state.ot_cur[1], t);
    NEW_PRIM(buf, p, POLY_F3);
    setlen(p, 4);
    setcode(p, 0x22);
    setXY3(p, x0 + 1, y0 + 1, x1 + 1, y1 + 1, x2 + 1, y2 + 1);
    setRGB0(p, color->r, color->g, color->b);
    addPrim(&world_state.ot_cur[1], p);
    NEW_PRIM(buf, t, DR_TPAGE);
    SetDrawTPage(t, 0, 1, GetTPage(0, 3, 0, 0));
    addPrim(&world_state.ot_cur[1], t);
}
