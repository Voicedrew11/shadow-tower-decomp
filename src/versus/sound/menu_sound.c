/*
 * VS.EXE: the menu sound effects and their bank (WIP module).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBSND.H>
#include <versus/sound/sound.h>
#include <game/sound/sound.h>

ADDRESS(0x8001c8b8, 0x40)
void play_cursor_sound(void)
{
    SsUtKeyOn(menu_sound_vab_id, 0, 11, 60, 0, 128, 128);
}

ADDRESS(0x8001c8f8, 0x40)
void play_cancel_sound(void)
{
    SsUtKeyOn(menu_sound_vab_id, 0, 13, 60, 0, 128, 128);
}

ADDRESS(0x8001c938, 0x40)
void play_refuse_sound(void)
{
    SsUtKeyOn(menu_sound_vab_id, 0, 14, 60, 0, 128, 128);
}

ADDRESS(0x8001c978, 0x40)
void play_confirm_sound(void)
{
    SsUtKeyOn(menu_sound_vab_id, 0, 12, 60, 0, 128, 128);
}

/* Opens the menu sound bank and transfers its body to SPU memory. */
ADDRESS(0x8001c9b8, 0x58)
void load_menu_sound_bank(void)
{
    u_char *body = menu_vab_body;

    SsVabTransBody(body, menu_sound_vab_id = SsVabOpenHead(menu_vab_head, -1));
    SsVabTransCompleted(SS_WAIT_COMPLETED);
}
