/*
 * ST.EXE object st.render: the world renderer and its neighbours as one
 * translation unit (WIP module, -G8): animated VRAM textures, the frame
 * buffers and primitives, the mesh drawers, the visibility lists, the world
 * and model drawers, the quads, fades, model loading and object slots, the
 * HUD and the menu text and screens, the lighting and the animation,
 * 0x80016878..0x80034f0c (the last function, anim_block_run, is a shared
 * fragment also linked into VS.EXE). Retail writes the constants of quad,
 * model_draw, model_load and the UI (0x80011000) before the switch tables
 * of texanim, the world object passes, the UI and anim (0x800113b0), each
 * table 8-aligned relative to 0x80011000: the order cc1 gives one -G8
 * object's read-only data. Where the object starts before texanim is not
 * fixed by its data.
 *
 * The code is in the fragments included below, in link order, one per
 * subsystem piece under src/game/. Statics and macros a later fragment
 * uses from an earlier one: OPAQUE (gfx/quad.c -> gfx/fade.c), PART_VERTEX
 * (world/world_draw_near.c -> world/world_draw_far.c), NEW_PRIM (ui/hud.c,
 * redefined identically in ui/text.c -> ui/ui_draw.c,
 * menu/equip_info_draw.c) and the text clip window statics (ui/text.c ->
 * save/card_screen_draw.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <psyq/libc.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <LIBETC.H>
#include <INLINE_C.H>
#include <game/core/memory.h>
#include <game/cd/cd.h>
#include <game/core/scratch.h>
#include <game/core/funcs.h>
#include <game/anim/anim.h>
#include <game/model/mesh.h>
#include <game/world/lighting.h>
#include <game/world/vis.h>
#include <RAND.H>
#include <kf/lib/null.h>
#include <LIBCD.H>
#include <game/gfx/tim.h>
#include <GTEMAC.H>
#include <LIBSND.H>
#include <game/model/model_load.h>
#include <LIBSPU.H>
#include <game/menu/menu.h>
#include <game/world/world_objects.h>
#include <game/effect/effect.h>
#include <game/ui/hud.h>
#include <game/ui/text.h>

RODATA(0x80011000, 0x4cc)
SDATA(0x80087ef4, 0x24)
SDATA(0x80087f1c, 0x18)
SDATA(0x80087f38, 0x30)
SDATA(0x80087f70, 0x14)
SDATA(0x80087f88, 0x8c)

/*
 * The module's first .sdata (retail 0x80087ed8..0x80087ef3, before quad's
 * literals): two RECTs and eight zero bytes nothing references, and the
 * NCDS input colour player_draw_equipment_model draws with (128, 128, 128), which it
 * loads $gp-relative.
 */
DATA(0x80087ed8, 0x8, ".sdata")
static const RECT DAT_80087ed8 = {320, 0, 320, 240};
DATA(0x80087ee0, 0x8, ".sdata")
static const RECT DAT_80087ee0 = {960, 256, 64, 240};
DATA(0x80087ee8, 0x4, ".sdata")
u_long equipment_model_rgb = 0x00808080;
DATA(0x80087eec, 0x8, ".sdata")
static u32 DAT_80087eec[2] = {0, 0};

#include "../../game/gfx/texanim.c"
#include "../../game/gfx/display.c"
#include "../../game/model/mesh.c"
#include "../../game/model/mesh_nccs.c"
#include "../../game/model/mesh_div.c"
#include "../../game/world/vis.c"
#include "../../game/world/world_draw_near.c"
#include "../../game/world/world_draw_far.c"
#include "../../game/gfx/quad.c"
#include "../../game/ui/loading_screen.c"
#include "../../game/gfx/fade.c"
#include "../../game/model/model_draw.c"
#include "../../game/model/model_load.c"
#include "../../game/world/world_objects.c"
#include "../../game/ui/hud.c"
#include "../../game/world/world_frame.c"
#include "../../game/ui/text.c"
#include "../../game/ui/ui_draw.c"
#include "../../game/menu/menu_draw.c"
#include "../../game/save/card_screen_draw.c"
#include "../../game/menu/dialog_draw.c"
#include "../../game/menu/shop_draw.c"
#include "../../game/menu/equip_info_draw.c"
#include "../../game/menu/creature_book_draw.c"
#include "../../game/menu/arrange_icons_draw.c"
#include "../../game/gfx/tim.c"
#include "../../game/world/lighting.c"
#include "../../game/anim/anim.c"

/* Unreferenced: the module's last .sdata word (0x80088014), after the menu
 * text's literals and before the effect module's. */
DATA(0x80088014, 0x4, ".sdata")
static u32 DAT_80088014 = 0;
