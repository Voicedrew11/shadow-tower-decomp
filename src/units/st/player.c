/*
 * ST.EXE: the player (WIP module, one translation unit): death and target
 * queries, status, wear and equipment, the per-frame player update and its
 * item, magic and area hooks, 0x8003bd14..0x800443ec. Retail keeps the
 * constants of the whole run before its switch tables (player's pool
 * 0x80011c7c, then player_8003e5e8's at 0x80011cb4, then both units'
 * tables from 0x80011cfc), which only one -G8 object produces.
 * Fragments in link order: status, equipment, damage, setup, hands,
 * motion, the per-frame update (game/player/). Two strays stay with their
 * neighbours: area_load_set_blocking ends player_status.c and
 * tim_load_images_at ends player_init.c.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <stdarg.h>
#include <kf/lib/null.h>
#include <RAND.H>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <INLINE_C.H>
#include <psyq/libc.h>
#include <st/cd.h>
#include <st/anim.h>
#include <st/data.h>
#include <st/effect.h>
#include <st/funcs.h>
#include <st/gfx.h>
#include <st/hud.h>
#include <st/light.h>
#include <st/menu.h>
#include <st/player.h>
#include <st/scratch.h>
#include <st/sound.h>
#include <st/vis.h>
#include <st/tim.h>
#include <st/card.h>
#include <st/item.h>
#include <st/menu_main.h>

RODATA(0x80011c7c, 0x29c)
SDATA(0x8008802c, 0x10)
SDATA(0x80088040, 0x10)
SDATA(0x80088054, 0x10)

#include "../../game/player/player_status.c"
#include "../../game/player/player_equipment.c"
#include "../../game/player/player_damage.c"
#include "../../game/player/player_init.c"
#include "../../game/player/player_hands.c"
#include "../../game/player/player_motion.c"
#include "../../game/player/player_update.c"
