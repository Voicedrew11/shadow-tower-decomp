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
/* The area request's prototype is not in scope before this object's code:
 * the calls in objects_update pass its last three arguments as
 * sign-extended bytes, as calls through an implicit declaration do (the
 * headers leave it out under this define; it is declared at the top of
 * game/player/player_warp.c). Likewise the HUD drawer world_render_frame
 * (game/ui/hud.h is not included): every call here sees it as a function
 * returning int, implicitly at first and then through the declaration in
 * game/item/ground_item.c, before ground_item_pick_up. */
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

RODATA(0x800125d0, 0x17c)

#include "../../game/object/object.c"
#include "../../game/object/objects_update.c"
#include "../../game/player/player_warp.c"
#include "../../game/item/ground_item.c"
