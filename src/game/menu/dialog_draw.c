/*
 * The yes/no dialogs: end game, game over and the save prompt.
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

ADDRESS(0x8002cd98, 0xec)
void menu_end_game_draw_dialog(void)
{
    MenuScratch *sp = MENU_SCRATCH;

    ui_draw_text(MESSAGE(MSG_END_GAME_PROMPT), 76, 92, &sp->style[0]);
    sp->style[0].b = sp->style[0].g = sp->style[0].r = 24;
    if (sp->cursor == 0) {
        ui_draw_text(MESSAGE(MSG_END_GAME_YES), 121, 136, &sp->style[2]);
        ui_draw_text(MESSAGE(MSG_END_GAME_NO), 189, 136, &sp->style[0]);
    } else {
        ui_draw_text(MESSAGE(MSG_END_GAME_YES), 121, 136, &sp->style[0]);
        ui_draw_text(MESSAGE(MSG_END_GAME_NO), 189, 136, &sp->style[2]);
    }
    ui_draw_window(40, 80, 240, 80);
}

ADDRESS(0x8002ce84, 0x74)
void menu_end_game_draw(void)
{
    MenuScratch *sp = MENU_SCRATCH;

    gfx_begin_frame();
    sp->style[0].b = sp->style[0].g = sp->style[0].r = 96;
    sp->style[2].r = 98;
    sp->style[2].g = 66;
    sp->style[2].b = 48;
    sp->style[0].cd = sp->style[2].cd = 57;
    menu_end_game_draw_dialog();
    gfx_flip();
    menu_draw_backdrop();
    gfx_draw_ot();
}

ADDRESS(0x8002cef8, 0x1b8)
void menu_game_over_draw(void)
{
    MenuScratch *sp = MENU_SCRATCH;
    short x[2] = {16, 10};

    gfx_begin_frame();
    sp->style[0].b = sp->style[0].g = sp->style[0].r = 96;
    sp->style[0].cd = 49;
    if (sp->blink_phase < 16)
        sp->blink_level = 8 - sp->blink_phase;
    else
        sp->blink_level = sp->blink_phase - 24;
    sp->cursor_color.r = (u8)sp->blink_level * 4 + 96;
    sp->cursor_color.g = (u8)sp->blink_level * 2 + 48;
    sp->cursor_color.b = 0;
    sp->cursor_rect.x = 93;
    sp->cursor_rect.y = sp->state.word * 24 + 118;
    sp->cursor_rect.w = 134;
    sp->cursor_rect.h = 16;
    ui_draw_rect_outline(&sp->cursor_rect, &sp->cursor_color, 257, 1);
    ui_add_draw_mode(1, 0, 0);
    ui_draw_text(MESSAGE(MSG_NEW_GAME), x[0] + 97, 120, &sp->style[0]);
    ui_draw_text(MESSAGE(MSG_LOAD_GAME), x[1] + 97, 144, &sp->style[0]);
    ui_draw_window(72, 100, 176, 80);
    gfx_flip();
    ClearImage(&world_state.draw[world_state.frame].clip, 0, 0, 0);
    gfx_draw_ot();
}

ADDRESS(0x8002d0b0, 0x12c)
void menu_save_prompt_draw(void)
{
    MenuScratch *sp = MENU_SCRATCH;

    gfx_begin_frame();
    sp->style[0].b = sp->style[0].g = sp->style[0].r = 96;
    sp->style[2].r = 98;
    sp->style[2].g = 66;
    sp->style[2].b = 48;
    sp->style[0].cd = sp->style[2].cd = 57;
    ui_draw_text(MESSAGE(MSG_SAVE_PROMPT), 92, 120, &sp->style[0]);
    if (sp->main_row == 0) {
        ui_draw_text(MESSAGE(MSG_SAVE_YES), 127, 152, &sp->style[2]);
        ui_draw_text(MESSAGE(MSG_SAVE_NO), 183, 152, &sp->style[0]);
    } else {
        ui_draw_text(MESSAGE(MSG_SAVE_YES), 127, 152, &sp->style[0]);
        ui_draw_text(MESSAGE(MSG_SAVE_NO), 183, 152, &sp->style[2]);
    }
    ui_draw_window(72, 100, 176, 80);
    gfx_flip();
    gfx_draw_ot();
}
