/*
 * ST.EXE: the pause menu and the screens it runs (WIP module,
 * 0x80058c04..0x80063638): the menu entry and page loop, the equipment
 * pictures and attribute totals, the figure recomputation, the equip info,
 * creature book, arrange items (icon view) and item use pages, the attribute point
 * screen, the shops, the area list, the options and the memory card
 * screens. One translation unit (-G8): its constant pool (.rodata
 * 0x800128d0..0x80013738) has no 8-byte break between functions, its
 * switch tables (0x80013738..0x80013880) follow, and GCC merged the screen
 * RECT {0, 0, 320, 480} (.sdata 0x800880ac) between fade_screen_to_black and
 * menu_save_prompt_run. The pool starts after st.sound_bank's switch table, so
 * the unit starts at 0x80058c04; src/game/menu/equip_open.c is a unit of its own
 * (its RECT literals repeat this unit's instead of merging with them).
 * Fragments in link order, each screen's run function (its drawer is in
 * st.render): the menu loop (game/menu/menu_main.c), equipment pictures,
 * the attribute totals (game/player/player_stats.c), equip info, creature
 * book, arrange icons, item use, shops, area list and options, the memory
 * card access and screen (game/save/card.c, card_screen.c), the dialogs.
 * CD_BUFFER stays here: equip_info.c, creature_book.c, arrange_icons.c
 * and use_item.c use it.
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
#include <st/memory.h>
#include <st/cd.h>
#include <st/data.h>
#include <st/gfx.h>
#include <st/mesh.h>
#include <st/scratch.h>
#include <st/vis.h>
#include <st/effect.h>
#include <st/menu.h>
#include <st/hud.h>
#include <st/area.h>
#include <st/funcs.h>
#include <st/player.h>
#include <st/sound.h>
#include <st/menu_main.h>
#include <st/stats.h>
#include <st/card.h>
#include <st/pad.h>
#include <st/save.h>
#include <st/item.h>

RODATA(0x800128d0, 0xfb0)
SDATA(0x800880a4, 0x3f)

/* The CD file buffer (cd_file_buffer) follows cd_state; these screens spell
 * it from cd_state's base, which GCC then shares with cd_state.load_cursor. */
#define CD_BUFFER ((u_long *)(&cd_state + 1))

#include "../../game/menu/menu_main.c"
#include "../../game/menu/equip_pictures.c"
#include "../../game/player/player_stats.c"
#include "../../game/menu/equip_info.c"
#include "../../game/menu/creature_book.c"
#include "../../game/menu/arrange_icons.c"
#include "../../game/menu/use_item.c"
#include "../../game/menu/shop.c"
#include "../../game/menu/options.c"
#include "../../game/save/card.c"
#include "../../game/save/card_screen.c"
#include "../../game/menu/dialogs.c"
