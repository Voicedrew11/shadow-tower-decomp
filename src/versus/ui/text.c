/*
 * Menu text: the text clip window statics, the glyph and text printers and the
 * number printers. card_list_draw.c reads the clip statics and ui_draw.c uses
 * NEW_PRIM, both defined here.
 * Part of VS.EXE object vs.ui (src/units/vs/ui.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <versus/core/data.h>
#include <versus/menu/menu.h>
#include <versus/save/card.h>

/* The text clip window (ST.EXE's text_clip_left..text_clip_dropped). */
DATA(0x80063390, 0x2, ".sbss")
static s16 text_clip_left;
DATA(0x80063392, 0x2, ".sbss")
static s16 text_clip_right;
DATA(0x80063394, 0x4, ".sbss")
static s32 text_clip_advance;
DATA(0x80063398, 0x4, ".sbss")
static s32 text_clip_on;
/* Unreferenced. */
DATA(0x8006339c, 0x4, ".sbss")
static s32 DAT_8006339c;
DATA(0x800633a0, 0x4, ".sbss")
static s32 text_clip_dropped;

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

/* Draws glyph `c` at (x, y): half-width codes below the split, full-width
 * codes after it. */
ADDRESS(0x8001d3f0, 0x4c8)
void ui_draw_glyph(u16 c, u16 x, u16 y, CVECTOR *color)
{
    StPacketBuffer *buf;
    POLY_FT4 *p;
    CVECTOR rgb;
    u16 half, cols, qw, qh, fw, ch;
    u16 split;
    u16 q, r;
    int n;

    if (VS_MENU_SCRATCH->font_mode == MENU_FONT_LOW_RES) {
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
        int u, v;

        r = c % (cols * 2);
        q = c / (cols * 2);
        u = r * half;
        v = ch * q;
        NEW_PRIM(buf, p, POLY_FT4);
        setUV4(p, u, v, half + u, v, u, ch + v, half + u, ch + v);
        if (text_clip_on) {
            if (text_scroll_mode == 1)
                x -= DAT_8006333e * (half + 1);
            else
                x -= text_scroll * (half + 1);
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
        int u, v;

        n = c - split / 2;
        r = n % cols;
        q = n / cols;
        u = fw * r;
        v = ch * q;
        NEW_PRIM(buf, p, POLY_FT4);
        setUV4(p, u, v, fw + u, v, u, ch + v, fw + u, ch + v);
        if (text_clip_on) {
            if (text_scroll_mode == 1)
                x -= DAT_8006333e * (half + 1);
            else
                x -= text_scroll * (half + 1);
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
        rgb.r -= 12;
        rgb.g -= 6;
        rgb.b -= 6;
    }
    setRGB0(p, rgb.r, rgb.g, rgb.b);
    if (color->cd & 0x80) {
        p->tpage = GetTPage(0, color->cd & 3, 896, 256);
        p->clut = GetClut(560, 496);
    } else {
        p->tpage = GetTPage(0, color->cd & 3, 960, 256);
        p->clut = GetClut(560, 495);
    }
    setlen(p, 9);
    setcode(p, 0x2e);
    addPrim(vs_gfx_state.ot_cur, p);
}

/* Draws a 0xffff-terminated glyph string; code 0 starts a new line. */
ADDRESS(0x8001d8b8, 0x114)
void ui_draw_text(u16 *s, u16 x, u16 y, CVECTOR *color)
{
    u16 left = x;
    u_int space = (color->cd & 0x7c) >> 2;
    int line;
    u_int split;
    u_int half;

    if (VS_MENU_SCRATCH->font_mode == MENU_FONT_LOW_RES) {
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
ADDRESS(0x8001d9cc, 0x27c)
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
    if (VS_MENU_SCRATCH->font_mode == MENU_FONT_LOW_RES)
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
ADDRESS(0x8001dc48, 0x244)
void ui_draw_number_fixed(u32 num, u16 x, u16 y, CVECTOR *color)
{
    u16 digit[8];
    int end;
    u8 leading = 1;
    u8 neg = 0;
    u8 n = NUMBER_DIGITS(num);
    u16 width = 7;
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
