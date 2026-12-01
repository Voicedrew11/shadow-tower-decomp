/*
 * 2D menu primitives: rectangle outlines and fills, images, draw modes,
 * gouraud quads and gradients, arrows, the menu backdrop, panels and
 * windows. talk_draw_overlay (the talk picture fade) sits among them. Uses
 * NEW_PRIM from <game/ui/prim_local.h>.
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
#include <game/ui/prim_local.h>

/* The body of a flat rectangle: the code (semi-transparent when `semi` is
 * 1), the tag linked in front of the ordering table's head, the corners
 * and the colour. */
#define FILL_F4(p, semi, x0, y0, x1, y1, x2, y2, x3, y3, color)    \
    (p)->code = (semi) == 1 ? 0x2a : 0x28;                     \
    (p)->tag = (*world_state.ot_cur & 0xffffff) | 0x05000000;  \
    setXY4(p, x0, y0, x1, y1, x2, y2, x3, y3);                 \
    setRGB0(p, (color)->r, (color)->g, (color)->b);            \
    *world_state.ot_cur = (u_long)(p) & 0xffffff

/* FILL_F4 over the rectangle with top left (x, y), width w and height h. */
#define FILL_RECT_F4(p, semi, x, y, w, h, color) \
    FILL_F4(p, semi, x, y, (x) + (w), y, x, (y) + (h), (x) + (w), (y) + (h), color)

/* Draws a rectangle outline: bars `border & 0xff` high at the top and
 * bottom and `border >> 8` wide at the sides. */
ADDRESS(0x80027d18, 0x508)
void ui_draw_rect_outline(RECT *r, CVECTOR *color, u16 border, u16 semi)
{
    POLY_F4 *p;
    StPacketBuffer *buf;
    short w = border >> 8;
    short h = border & 0xff;

    NEW_PRIM(buf, p, POLY_F4);
    FILL_RECT_F4(p, semi, r->x, r->y, r->w, h, color);
    NEW_PRIM(buf, p, POLY_F4);
    FILL_RECT_F4(p, semi, r->x, r->y + r->h - h, r->w, h, color);
    NEW_PRIM(buf, p, POLY_F4);
    FILL_RECT_F4(p, semi, r->x, r->y + h, w, r->h - h * 2, color);
    NEW_PRIM(buf, p, POLY_F4);
    FILL_RECT_F4(p, semi, r->x + r->w - w, r->y + h, w, r->h - h * 2, color);
}

/* Fills a rectangle (semi-transparent when `semi` is 1). */
ADDRESS(0x80028220, 0x144)
void ui_fill_rect(RECT *r, CVECTOR *color, u16 semi)
{
    POLY_F4 *p;
    StPacketBuffer *buf;

    NEW_PRIM(buf, p, POLY_F4);
    FILL_F4(p, semi, r->x, r->y, r->x + r->w, r->y, r->x, r->y + r->h, r->x + r->w, r->y + r->h,
            color);
}

/*
 * Draws the texture rectangle `tex` (VRAM page from its x/y, u/v from the
 * low bits) over `r` with CLUT `clut`, tinted by `color` (grey when NULL).
 * `mode`: bit 0 semi-transparent, bits 1-2 blend rate, bits 3-4 colour
 * depth, bits 5-6 flip (1 horizontal, 2 vertical).
 */
ADDRESS(0x80028364, 0x344)
void ui_draw_image(RECT *r, DVECTOR *tex, DVECTOR *clut, CVECTOR *color, int mode)
{
    POLY_FT4 *p;
    StPacketBuffer *buf;
    int semi = mode & 1;
    int abr = (mode >> 1) & 3;
    int tp = (mode >> 3) & 3;
    int flip = (mode >> 5) & 3;
    short tx, ty;
    u8 u0, v0, u1, v1;

    NEW_PRIM(buf, p, POLY_FT4);
    tx = tex->vx & 0xffc0;
    ty = tex->vy & 0xff00;
    u0 = tex->vx & 0x3f;
    v0 = tex->vy;
    if (tp == 0) {
        if (u0 < 64)
            u0 *= 4;
        else
            u0 = 255;
    } else if (tp == 1) {
        if (u0 < 128)
            u0 *= 2;
        else
            u0 = 255;
    }
    u1 = 255;
    if (u0 + r->w < 256)
        u1 = u0 + r->w;
    v1 = 255;
    if (v0 + r->h < 256)
        v1 = v0 + r->h;
    p->tpage = GetTPage(tp, abr, tx, ty);
    p->clut = GetClut(clut->vx, clut->vy);
    if (color == NULL) {
        setRGB0(p, 128, 128, 128);
    } else {
        setRGB0(p, color->r, color->g, color->b);
    }
    p->tag = (*world_state.ot_cur & 0xffffff) | 0x09000000;
    setXY4(p, r->x, r->y, r->x + r->w, r->y, r->x, r->y + r->h, r->x + r->w, r->y + r->h);
    if (flip == 1)
        setUV4(p, u1 - 1, v0, u0 - 1, v0, u1 - 1, v1, u0 - 1, v1);
    else if (flip == 2)
        setUV4(p, u0, v1 - 1, u1, v1 - 1, u0, v0 - 1, u1, v0 - 1);
    else
        setUV4(p, u0, v0, u1, v0, u0, v1, u1, v1);
    p->code = semi ? 0x2e : 0x2c;
    *world_state.ot_cur = (u_long)p & 0xffffff;
}

/* Adds a draw-mode primitive selecting the texture page at (x, y) with
 * blend rate `abr`. */
ADDRESS(0x800286a8, 0xdc)
void ui_add_draw_mode(int abr, int x, int y)
{
    DR_MODE *p;
    StPacketBuffer *buf;

    NEW_PRIM(buf, p, DR_MODE);
    SetDrawMode(p, 0, 0, GetTPage(0, abr, x, y), NULL);
    addPrim(world_state.ot_cur, p);
}

/* Card fade states in world_state.talk_overlay_state. */
#define CARD_FADE_IN 1
#define CARD_SHOW_IN 2
#define CARD_SHOW 3
#define CARD_SHOW_OUT 4
#define CARD_DONE 5
#define CARD_FADE_OUT 6

/*
 * Steps the talk picture overlay one frame: fades the screen, fades the
 * TALKMSG.T picture talk_load_image uploads in and out, and counts the
 * frames in talk_frame (talk_overlay_mode is the picture mode,
 * talk_fade_length the fade length).
 */
ADDRESS(0x80028784, 0x4a8)
void talk_draw_overlay(void)
{
    RECT screen = {0, 0, 320, 240};
    RECT card = {32, 132, 255, 255};
    CVECTOR fill;
    CVECTOR tint;
    DVECTOR tex = {960, 256};
    DVECTOR clut = {560, 495};

    if (world_state.talk_overlay_mode == 1) {
        tex.vy = 0;
        clut.vx = 0;
        clut.vy = 511;
    }
    if (world_state.talk_fade_length == 0)
        world_state.talk_fade_length = 1;
    switch (world_state.talk_overlay_state) {
    case CARD_FADE_IN:
        if (world_state.talk_overlay_mode != 3)
            fill.r = fill.g = fill.b = (world_state.talk_frame << 4) / world_state.talk_fade_length;
        else
            fill.r = fill.g = fill.b = 255;
        ui_fill_rect(&screen, &fill, 1);
        ui_add_draw_mode(2, 0, 0);
        break;
    case CARD_SHOW_IN:
        if (game_settings.subtitles == 1 || world_state.talk_overlay_mode == 2) {
            tint.r = tint.g = tint.b = world_state.talk_frame << 3;
            ui_draw_image(&card, &tex, &clut, &tint, 3);
            if (world_state.talk_frame >= 16)
                world_state.talk_overlay_state = CARD_SHOW;
        } else {
            world_state.talk_overlay_state = CARD_SHOW;
        }
        break;
    case CARD_SHOW:
        if (game_settings.subtitles == 1 || world_state.talk_overlay_mode == 2) {
            tint.r = tint.g = tint.b = 128;
            if (talk_stream_file == 25 || talk_stream_file == 30 || talk_stream_file == 5)
                ui_draw_image(&card, &tex, &clut, &tint, 2);
            else
                ui_draw_image(&card, &tex, &clut, &tint, 3);
        }
        break;
    case CARD_SHOW_OUT:
        if (game_settings.subtitles == 1 || world_state.talk_overlay_mode == 2) {
            tint.r = tint.g = tint.b = (16 - world_state.talk_frame) << 3;
            ui_draw_image(&card, &tex, &clut, &tint, 3);
            if (world_state.talk_frame >= 16)
                world_state.talk_overlay_state = CARD_DONE;
        } else {
            world_state.talk_overlay_state = CARD_DONE;
        }
        break;
    case CARD_FADE_OUT:
        if (world_state.talk_overlay_mode != 3)
            fill.r = fill.g = fill.b =
                ((world_state.talk_fade_length - world_state.talk_frame) << 4) / world_state.talk_fade_length;
        else
            fill.r = fill.g = fill.b = 255;
        ui_fill_rect(&screen, &fill, 1);
        ui_add_draw_mode(2, 0, 0);
        break;
    default:
        return;
    }
    if (world_state.talk_overlay_mode == 0 && world_state.talk_overlay_state >= CARD_SHOW_IN &&
        world_state.talk_overlay_state < CARD_FADE_OUT) {
        fill.r = fill.g = fill.b = 16;
        ui_fill_rect(&screen, &fill, 1);
        ui_add_draw_mode(2, 0, 0);
    }
    if (world_state.talk_overlay_mode == 3) {
        fill.r = fill.g = fill.b = 255;
        ui_fill_rect(&screen, &fill, 1);
        ui_add_draw_mode(2, 0, 0);
    }
    world_state.talk_frame++;
}

/* Draws a Gouraud quad: corner positions and colours in setXY4 order. */
ADDRESS(0x80028c2c, 0x18c)
void ui_draw_gouraud_quad(DVECTOR *xy, CVECTOR *rgb, int semi)
{
    StPacketBuffer *buf;
    POLY_G4 *p;

    NEW_PRIM(buf, p, POLY_G4);
    p->tag = (*world_state.ot_cur & 0xffffff) | 0x08000000;
    setRGB0(p, rgb[0].r, rgb[0].g, rgb[0].b);
    setRGB1(p, rgb[1].r, rgb[1].g, rgb[1].b);
    setRGB2(p, rgb[2].r, rgb[2].g, rgb[2].b);
    setRGB3(p, rgb[3].r, rgb[3].g, rgb[3].b);
    setXY4(p, xy[0].vx, xy[0].vy, xy[1].vx, xy[1].vy, xy[2].vx, xy[2].vy, xy[3].vx, xy[3].vy);
    p->code = semi == 0 ? 0x38 : 0x3a;
    *world_state.ot_cur = (u_long)p & 0xffffff;
}

/* Fills `r` with a vertical gradient from `edge` at the top and bottom to
 * `mid` across the middle. */
ADDRESS(0x80028db8, 0x3b4)
void ui_fill_rect_gradient(RECT *r, CVECTOR *mid, CVECTOR *edge, int semi)
{
    StPacketBuffer *buf;
    StPacketBuffer *lower;
    POLY_G4 *p;
    RECT b;

    b = *r;
    b.h = b.h >> 1;
    NEW_PRIM(buf, p, POLY_G4);
    p->code = semi == 0 ? 0x38 : 0x3a;
    p->tag = (*world_state.ot_cur & 0xffffff) | 0x08000000;
    setRGB0(p, edge->r, edge->g, edge->b);
    setRGB1(p, edge->r, edge->g, edge->b);
    setRGB2(p, mid->r, mid->g, mid->b);
    setRGB3(p, mid->r, mid->g, mid->b);
    setXY4(p, b.x, b.y, b.x + b.w, b.y, b.x, b.y + b.h, b.x + b.w, b.y + b.h);
    *world_state.ot_cur = (u_long)p & 0xffffff;
    b = *r;
    b.h = b.h >> 1;
    b.y += b.h;
    NEW_PRIM(lower, p, POLY_G4);
    p->code = semi == 0 ? 0x38 : 0x3a;
    p->tag = (*world_state.ot_cur & 0xffffff) | 0x08000000;
    setRGB0(p, mid->r, mid->g, mid->b);
    setRGB1(p, mid->r, mid->g, mid->b);
    setRGB2(p, edge->r, edge->g, edge->b);
    setRGB3(p, edge->r, edge->g, edge->b);
    setXY4(p, b.x, b.y, b.x + b.w, b.y, b.x, b.y + b.h, b.x + b.w, b.y + b.h);
    *world_state.ot_cur = (u_long)p & 0xffffff;
}

/* Draws a triangle filling `r` that points along `dir` (0, 1024, 2048 or
 * 3072), over a copy offset by one pixel. */
ADDRESS(0x8002916c, 0x320)
void ui_draw_arrow(RECT *r, CVECTOR *color, u16 dir)
{
    short x0 = 0, x1 = 0, x2 = 0, y0 = 0, y1 = 0, y2 = 0;
    StPacketBuffer *buf;
    POLY_F3 *p;

    switch (dir) {
    case 0:
        x0 = r->x - r->h / 2;
        x1 = r->x + r->h / 2;
        x2 = x0;
        y0 = r->y - r->w / 2;
        y1 = r->y;
        y2 = y1 + r->w / 2;
        break;
    case 1024:
        x0 = r->x - r->w / 2;
        x1 = r->x;
        x2 = x1 + r->w / 2;
        y0 = r->y - r->h / 2;
        y1 = r->y + r->h / 2;
        y2 = y0;
        break;
    case 2048:
        x0 = r->x + r->h / 2;
        x1 = r->x - r->h / 2;
        x2 = x0;
        y0 = r->y - r->w / 2;
        y1 = r->y;
        y2 = y1 + r->w / 2;
        break;
    case 3072:
        x0 = r->x - r->w / 2;
        x1 = r->x;
        x2 = x1 + r->w / 2;
        y0 = r->y + r->h / 2;
        y1 = r->y - r->h / 2;
        y2 = y0;
        break;
    }
    NEW_PRIM(buf, p, POLY_F3);
    setlen(p, 4);
    setcode(p, 0x22);
    setXY3(p, x0, y0, x1, y1, x2, y2);
    setRGB0(p, color->r, color->g, color->b);
    addPrim(world_state.ot_cur, p);
    NEW_PRIM(buf, p, POLY_F3);
    setlen(p, 4);
    setcode(p, 0x22);
    setXY3(p, x0 + 1, y0 + 1, x1 + 1, y1 + 1, x2 + 1, y2 + 1);
    setRGB0(p, color->r, color->g, color->b);
    addPrim(world_state.ot_cur, p);
}

/* Copies the screen into the spare buffer's image and darkens it. */
ADDRESS(0x8002948c, 0xbc)
void menu_draw_backdrop(void)
{
    RECT screen = {0, 0, 320, 240};
    CVECTOR shade = {32, 32, 32};

    LoadImage(&world_state.draw[world_state.frame].clip, world_state.packets[1].end);
    ui_fill_rect(&screen, &shade, 1);
    ui_add_draw_mode(2, 0, 0);
}

/* Draws a menu panel: a dark fill over a lighter border, both blended. */
ADDRESS(0x80029548, 0xd0)
void ui_draw_panel(int x, int y, int w, int h)
{
    MENU_SCRATCH->border_color.g = 80;
    MENU_SCRATCH->border_color.r = 80;
    MENU_SCRATCH->border_color.b = 96;
    MENU_SCRATCH->fill_color.g = 40;
    MENU_SCRATCH->fill_color.r = 40;
    MENU_SCRATCH->rect.x = x;
    MENU_SCRATCH->rect.y = y;
    MENU_SCRATCH->rect.w = w;
    MENU_SCRATCH->rect.h = h;
    MENU_SCRATCH->fill_color.b = 48;
    MENU_SCRATCH->inner_rect.x = x + 2;
    MENU_SCRATCH->inner_rect.y = y + 1;
    MENU_SCRATCH->inner_rect.w = w - 4;
    MENU_SCRATCH->inner_rect.h = h - 2;
    ui_fill_rect(&MENU_SCRATCH->inner_rect, &MENU_SCRATCH->fill_color, 1);
    ui_add_draw_mode(2, 0, 0);
    ui_fill_rect(&MENU_SCRATCH->rect, &MENU_SCRATCH->border_color, 1);
    ui_add_draw_mode(0, 0, 0);
}

/* Tile modes for ui_draw_image: semi-transparent, optionally flipped. */
#define TILE (1)
#define TILE_HFLIP (1 | 1 << 5)
#define TILE_VFLIP (1 | 2 << 5)

/*
 * Draws a window frame from 16x16 tiles of the menu texture page: corners,
 * edges, an inner bevel and the filled middle, then a grey blended wash.
 */
ADDRESS(0x80029618, 0x55c)
void ui_draw_window(short x, short y, short w, short h)
{
    MenuScratch *sp = MENU_SCRATCH;
    RECT r;
    CVECTOR wash = {48, 48, 48};
    int rows, columns;

    sp->rect.w = 16;
    sp->rect.h = 16;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 504;
    sp->tex_pos.vx = 612;
    sp->rect.x = x;
    sp->rect.y = y;
    sp->tex_pos.vy = 400;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
    sp->rect.y = y + h - 16;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);
    sp->rect.x = x + w - 16;
    sp->rect.y = y;
    sp->tex_pos.vx = 620;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
    sp->rect.y = y + h - 16;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);
    sp->rect.x = x;
    sp->rect.y = y + 16;
    sp->tex_pos.vx = 604;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
    sp->rect.y = y + h - 32;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);
    sp->rect.x = x + w - 16;
    sp->rect.y = y + 16;
    sp->tex_pos.vx = 596;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
    sp->rect.y = y + h - 32;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);

    sp->rect.y = y + 32;
    sp->rect.x = x;
    sp->tex_pos.vx = 624;
    rows = h / 16 - 4;
    while (rows--) {
        sp->rect.x = x;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_HFLIP);
        sp->rect.x = x + w - 16;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
        sp->rect.y += 16;
    }
    sp->rect.x = x + 16;
    sp->tex_pos.vx = 616;
    columns = w / 16 - 2;
    while (columns--) {
        sp->rect.y = y;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
        sp->rect.y = y + h - 16;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);
        sp->rect.x += 16;
    }
    sp->rect.x = x + 16;
    sp->tex_pos.vx = 608;
    columns = w / 16 - 2;
    while (columns--) {
        sp->rect.y = y + 16;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
        sp->rect.y = y + h - 32;
        ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE_VFLIP);
        sp->rect.x += 16;
    }
    sp->rect.y = y + 32;
    sp->tex_pos.vx = 600;
    rows = h / 16 - 4;
    while (rows--) {
        sp->rect.x = x + 16;
        columns = w / 16 - 2;
        while (columns--) {
            ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, TILE);
            sp->rect.x += 16;
        }
        sp->rect.y += 16;
    }
    r.x = x;
    r.y = y;
    r.w = w;
    r.h = h;
    ui_fill_rect(&r, &wash, 1);
    ui_add_draw_mode(2, 0, 0);
}
