/*
 * VS.EXE: a screen frame with the emblem panel (WIP module), shaped as
 * ST.EXE's menu_creature_book_draw (src/game/menu/creature_book_draw.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <versus/menu/menu.h>
#include <game/gfx/gfx.h>

/* The two unused initializers: 8 and 4 bytes, so .sdata under -G8. */
SDATA(0x800632b8, 0xc)

ADDRESS(0x800228d8, 0x128)
void menu_item_request_draw(int page) {
    RECT unused = { 319, 110, 24, 16 };
    CVECTOR unused2 = { 16, 48, 16 };
    VsMenuScratch *sp = VS_MENU_SCRATCH;

    gfx_begin_frame();
    sp->style[0].r = sp->style[3].r = 96;
    sp->style[0].g = sp->style[3].g = 96;
    sp->style[0].b = sp->style[3].b = 96;
    sp->style[0].cd = 73;
    sp->style[3].cd = 49;
    if (sp->blink_phase < 16) {
        sp->blink_level = 8 - sp->blink_phase;
    } else {
        sp->blink_level = sp->blink_phase - 24;
    }

    sp->cursor_color.b = 0;
    sp->cursor_color.r = (u8)sp->blink_level * 4 + 96;
    sp->cursor_color.g = (u8)sp->blink_level * 2 + 48;
    if (sp->mode & 0x8000) {
        menu_draw_button_prompt();
    }

    menu_item_request_draw_list();
    menu_item_request_draw_details(page);
    menu_draw_background();
    gfx_end_frame();
}
