/*
 * ST.EXE: table B (vis_table_b.entries: doors, traps, warps and the other
 * fixed things of an area) and table C (items lying in the areas) as one
 * translation unit (WIP module, -G8: the two shake amounts are
 * $gp-relative statics): loading and running table B, the per-frame pass
 * objects_update, warps, table C and its pick-ups, 0x8004f53c..0x80053d38.
 * Retail's switch tables of the table B code (0x800125d0), objects_update
 * and ground_items_update follow one another, each 8-aligned relative to
 * 0x800125d0, which is 4 mod 8 relative to st.creature_attack's tables
 * before them: one object's read-only data.
 * Fragments in link order: table B (game/object/object.c), its per-frame
 * pass (objects_update.c), the warps (game/player/player_warp.c), table C
 * (game/item/ground_item.c).
 */
/* Retail compiled this object without the area request's prototype in
 * scope: the calls in objects_update pass its last three arguments as
 * sign-extended bytes, as calls through an implicit declaration do, so the
 * headers leave the u8/s8 prototype out under this define and the object
 * declares the parameters with the promoted types its calls pass (below).
 * Likewise the HUD drawer world_render_frame (game/ui/hud.h is not
 * included): every call here sees it as a function returning int, see
 * game/object/object.c. */
#define ST_AREA_REQUEST_LOAD_OLD_STYLE
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/core/data.h>
#include <game/cd/cd.h>
#include <game/gfx/gfx.h>
#include <game/area/area.h>
#include <game/world/lighting.h>
#include <game/player/player.h>
#include <game/effect/effect.h>
#include <game/core/funcs.h>
#include <game/world/vis.h>
#include <kf/lib/null.h>
#include <game/menu/menu.h>
#include <INLINE_C.H>

/* src/game/area/area_load.c, as this object's calls pass the arguments
 * (promoted; the definition takes u8 a0..a4, s8 f0..f2 and u8 f3..f5). */
KF_VALUELESS_S32 area_request_load(int a0, int a1, int a2, int a3, int a4, int f0, int f1, int f2,
                                   int f3, int f4, int f5);

RODATA(0x800125d0, 0x17c)

#include "../../game/object/object.c"
#include "../../game/object/objects_update.c"
#include "../../game/player/player_warp.c"
#include "../../game/item/ground_item.c"
