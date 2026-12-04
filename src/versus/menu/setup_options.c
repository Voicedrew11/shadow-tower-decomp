/*
 * VS.EXE: the versus setup page (WIP module): its seven option lines with
 * the cursor bar, then both players' requested items in framed boxes.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#define VS_PICKED_PAIR
#include <versus/core/data.h>
#include <versus/menu/menu.h>
#include <versus/core/main.h>

/* menu_vs_setup_draw_options's bar and shade initializers. */
RODATA(0x80011260, 0x30)
/* The dimmed text colour for options that do not apply. */
SDATA(0x800632c4, 0x4)

CVECTOR DAT_800632c4 = { 48, 48, 48, 73 };

/* Whether each player has a fighter for the options (bss, unowned). */

ADDRESS(0x80022a00, 0x514)
void menu_vs_setup_draw_options(void) {
    DVECTOR bar[4] = { { 96, 60 }, { 234, 60 }, { 64, 70 }, { 246, 70 } };
    CVECTOR lit[4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 128, 64, 0, 0 }, { 128, 64, 0, 0 } };
    CVECTOR dim[4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 64, 128, 0 }, { 0, 64, 128, 0 } };
    DVECTOR tex;
    VsMenuScratch *sp = VS_MENU_SCRATCH;
    int i;

    tex.vx = 640;
    tex.vy = 124;
    sp->tex_pos.vx = 896;
    sp->tex_pos.vy = 496;
    sp->clut_pos.vx = 544;
    sp->clut_pos.vy = 505;
    sp->rect.x = 48;
    sp->rect.y = 20;
    sp->rect.w = 255;
    sp->rect.h = 16;
    ui_draw_image(&sp->rect, &sp->tex_pos, &sp->clut_pos, NULL, 3);
    for (i = 0; i < 7; i++) {
        switch (i) {
        case 3:
            if (save_loaded_1p) {
                ui_draw_text(VS_MESSAGE(i), 59, i * 20 + 56, &sp->style[0]);
            } else {
                ui_draw_text(VS_MESSAGE(i), 59, i * 20 + 56, &DAT_800632c4);
            }

            break;
        case 4:
            if (save_loaded_2p) {
                ui_draw_text(VS_MESSAGE(i), 59, i * 20 + 56, &sp->style[0]);
            } else {
                ui_draw_text(VS_MESSAGE(i), 59, i * 20 + 56, &DAT_800632c4);
            }

            break;
        case 5:
        case 6:
            if (save_loaded_1p && save_loaded_2p) {
                ui_draw_text(VS_MESSAGE(i), 84, i * 20 + 56, &sp->style[0]);
            } else {
                ui_draw_text(VS_MESSAGE(i), 84, i * 20 + 56, &DAT_800632c4);
            }

            break;
        default:
            ui_draw_text(VS_MESSAGE(i), 94, i * 20 + 56, &sp->style[0]);
            break;
        }

        if (i == sp->main_row) {
            ui_draw_gouraud_quad(bar, lit, 1);
        } else {
            ui_draw_gouraud_quad(bar, dim, 1);
        }

        ui_add_draw_mode(1, 0, 0);
        bar[0].vy += 20;
        bar[1].vy += 20;
        bar[2].vy += 20;
        bar[3].vy += 20;
    }

    ui_draw_text(VS_MESSAGE(8), 296, 64, &sp->style[0]);
    sp->image_rect.x = 396;
    sp->image_rect.y = 84;
    sp->image_rect.w = 56;
    sp->image_rect.h = 28;
    if (requested_items[0] != -1) {
        sp->style[0].cd |= 0x80;
        ui_draw_text(VS_ITEM_NAME(requested_items[0]), 294, 116, &sp->style[0]);
        sp->style[0].cd &= 0x7f;
        ui_draw_image(&sp->image_rect, &tex, NULL, NULL, 16);
    }

    sp->rect.x = 280;
    sp->rect.y = 60;
    sp->rect.w = 292;
    sp->rect.h = 74;
    sp->border_color.r = 48;
    sp->border_color.g = 48;
    sp->border_color.b = 48;
    ui_draw_rect_outline(&sp->rect, &sp->border_color, 513, 1);
    ui_add_draw_mode(1, 0, 0);
    ui_draw_text(VS_MESSAGE(9), 296, 144, &sp->style[0]);
    sp->image_rect.y = 164;
    tex.vy += 28;
    if (requested_item_2p != -1) {
        sp->style[0].cd |= 0x80;
        ui_draw_text(VS_ITEM_NAME(requested_item_2p), 294, 196, &sp->style[0]);
        sp->style[0].cd &= 0x7f;
        ui_draw_image(&sp->image_rect, &tex, NULL, NULL, 16);
    }

    sp->rect.y = 140;
    ui_draw_rect_outline(&sp->rect, &sp->border_color, 513, 1);
    ui_add_draw_mode(1, 0, 0);
}
