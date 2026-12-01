/*
 * ST.EXE: the equipment screen and an id grid screen (WIP module, one
 * translation unit): the slot list, the candidate list of one slot, the
 * magic sub-list and their panels, then two four-column grids of table C ids
 * the player moves between, its frame and its CD loads (sharing the id grid
 * layout and panels of src/game/menu/arrange_icons_draw.c, ArrangeGrids).
 * The screen's open and close (0x800637c0, 0x80063954) sit in band P's
 * range. Retail keeps the id grid's
 * constants (0x800138a0) between the equipment screen's (0x80013880) and the
 * equipment screen's switch tables (0x800138d8), which only one -G8 object
 * produces.
 * Fragments in link order: the equipment screen and its drawing
 * (game/menu/equip.c, equip_draw.c), the arrange list screen and its
 * drawing (arrange_list.c, arrange_list_draw.c). Strays kept with their
 * neighbours: cd_queue_busy opens arrange_list.c, debug_pan_display ends
 * arrange_list_draw.c.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <st/memory.h>
#include <st/cd.h>
#include <st/data.h>
#include <st/gfx.h>
#include <st/effect.h>
#include <st/text.h>
#include <st/menu.h>
#include <st/vis.h>
#include <st/equip_menu.h>
#include <st/card.h>
#include <st/sound.h>
#include <st/funcs.h>
#include <psyq/kernel.h>
#include <LIBETC.H>
#include <LIBSN.H>
#include <psyq/libc.h>
#include <st/idgrid.h>
#include <st/pad.h>
#include <st/menu_main.h>

RODATA(0x80013880, 0xf4)
SDATA(0x8008810c, 0x7c)

#include "../../game/menu/equip.c"
#include "../../game/menu/equip_draw.c"
#include "../../game/menu/arrange_list.c"
#include "../../game/menu/arrange_list_draw.c"
