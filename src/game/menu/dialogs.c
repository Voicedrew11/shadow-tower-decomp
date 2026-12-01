/*
 * The menu's small dialogs: the quit dialog, the pause screen, the
 * two-choice game over page and the save prompt.
 * Part of ST.EXE object st.menu (src/units/st/menu.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <psyq/kernel.h>
#include <psyq/libc.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/model/mesh.h>
#include <game/core/scratch.h>
#include <game/world/vis.h>
#include <game/effect/effect.h>
#include <game/menu/menu.h>
#include <game/ui/hud.h>
#include <game/area/area.h>
#include <game/core/funcs.h>
#include <game/player/player.h>
#include <game/sound/sound.h>
#include <game/menu/menu_main.h>
#include <game/player/stats.h>
#include <game/save/card.h>
#include <game/input/pad.h>
#include <game/save/save.h>
#include <game/item/item.h>

/*
 * The quit dialog: returns 1 after setting game_exit_request to 2 (leave for
 * TITLE.EXE) when the first choice is confirmed, else 0.
 */
ADDRESS(0x80063078, 0x134)
int menu_end_game_run(void)
{
    MenuScratch *sp = MENU_SCRATCH;

    sp->cursor = 1;
    pad_clear_input();
    while (1) {
        if (pad_state.pressed & PAD_BUTTON_CIRCLE) {
            play_cancel_sound();
            pad_state.pressed = 0;
            break;
        }
        if (pad_state.pressed_repeat & PAD_BUTTON_LEFT) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->cursor = 0;
        }
        if (pad_state.pressed_repeat & PAD_BUTTON_RIGHT) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->cursor = 1;
        }
        if (pad_state.pressed & PAD_BUTTON_CROSS) {
            play_confirm_sound();
            pad_state.pressed = 0;
            if (sp->cursor != 0)
                break;
            game_exit_request = 2;
            return 1;
        }
        frame_rate_update();
        menu_end_game_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }
    pad_clear_input();
    return 0;
}

/*
 * The pause screen: runs pause_screen_draw until button 8, keeping the play
 * clock (viewer.play_frames/unk34) still.
 * The controller owner becomes live after the draw setup. The explicit
 * top-tested wait keeps the button read before each pair of frame calls.
 */
ADDRESS(0x800631ac, 0xb4)
void pause_screen_run(void)
{
    s32 seconds = viewer.play_seconds;
    u8 frames = viewer.play_frames;
    PadState *pad;

    cd_wait_idle();
    menu_store_screen();
    pad_clear_input();
    DrawSync(0);
    pad = &pad_state;
pause_wait:
    if (pad->pressed & PAD_BUTTON_START)
        goto pause_done;
    frame_rate_update();
    pause_screen_draw();
    goto pause_wait;
pause_done:
    pad_clear_input();
    menu_restore_screen();
    viewer.play_seconds = seconds;
    viewer.play_frames = frames;
}

/*
 * A two-choice page over the menu font (CD archive 3 member 0): returns
 * the choice.
 */
ADDRESS(0x80063260, 0x174)
int menu_game_over_run(void)
{
    MenuScratch *sp = MENU_SCRATCH;
    u8 *p;

    sp->image_vram[0].vx = 960;
    sp->image_vram[0].vy = 256;
    sp->image_vram[1].vx = 560;
    sp->image_vram[1].vy = 495;
    cd_wait_idle();
    p = (u8 *)cd_file_buffer;
    cd_read_member(ARCHIVE_STAT, STAT_MESSAGES, (u_long *)p);
    copy_words((u32 *)&menu_messages, (u32 *)(p + 4), 5376);
    p += *(u32 *)p + 4;
    tim_load_images_at(p + 4, &sp->image_vram[0], &sp->image_vram[1], 1);
    sp->state.word = 0;
    sp->blink_phase = 0;
    pad_clear_input();
    while (1) {
        if (pad_state.pressed & PAD_BUTTON_CROSS) {
            play_confirm_sound();
            pad_state.pressed = 0;
            break;
        }
        if (pad_state.pressed_repeat & PAD_BUTTON_DOWN) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->state.word = 1;
        }
        if (pad_state.pressed_repeat & PAD_BUTTON_UP) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->state.word = 0;
        }
        sp->font_mode = MENU_FONT_LOW_RES;
        frame_rate_update();
        menu_game_over_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }
    pad_clear_input();
    return sp->state.word;
}

/*
 * The memory card choice screen: loads the menu messages and image, then
 * runs the two-row choice until a row is confirmed; row 0 runs the save
 * screen (card_screen_run) and returns once it reports 1.
 */
ADDRESS(0x800633d4, 0x264)
void menu_save_prompt_run(void)
{
    MenuScratch *sp = MENU_SCRATCH;
    RECT clear = {0, 0, 320, 480};
    u_long *image;
    int result;

    sp->image_vram[0].vx = 960;
    sp->image_vram[0].vy = 256;
    sp->image_vram[1].vx = 560;
    sp->image_vram[1].vy = 495;
    cd_wait_idle();
    image = cd_file_buffer;
    cd_read_member(ARCHIVE_STAT, STAT_MESSAGES, image);
    copy_words((u32 *)&menu_messages, (image + 1), 5376);
    image = (u_long *)((u8 *)image + (cd_file_buffer[0] + 4));
    tim_load_images_at(image + 1, &sp->image_vram[0], &sp->image_vram[1], 1);
    ClearImage(&clear, 0, 0, 0);
    sp->main_row = 0;
    sp->blink_phase = 0;
    pad_clear_input();
    sp->rect.x = 0;
    sp->rect.y = 0;
    sp->rect.w = 320;
    sp->rect.h = 240;
    for (;;) {
        if (pad_state.pressed & PAD_BUTTON_CROSS) {
            pad_state.pressed = 0;
            play_confirm_sound();
            if (sp->main_row != 0)
                break;
            ClearImage(&clear, 0, 0, 0);
            cd_wait_idle();
            area_save_snapshot(area_state.loaded_area);
            anim_free_all_for_menu();
            pad_clear_input();
            pad_vibrate(0);
            card_screen_open(1, 0);
            sp->save_fresh = 1;
            result = card_screen_run(0);
            pad_clear_input();
            card_screen_close();
            if (result == 1)
                break;
        }
        if (pad_state.pressed_repeat & PAD_BUTTON_LEFT) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->main_row = 0;
        }
        if (pad_state.pressed_repeat & PAD_BUTTON_RIGHT) {
            play_cursor_sound();
            pad_state.pressed_repeat = 0;
            sp->main_row = 1;
        }
        sp->font_mode = MENU_FONT_LOW_RES;
        frame_rate_update();
        menu_save_prompt_draw();
        sp->blink_phase = (sp->blink_phase + 1) % 32;
    }
    pad_clear_input();
    ClearImage(&clear, 0, 0, 0);
}
