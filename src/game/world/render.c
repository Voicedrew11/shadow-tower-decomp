/*
 * ST.EXE object st.render's head: its range claims and its first .sdata.
 * st.render is the world renderer and its neighbours as one translation
 * unit (-G8): animated VRAM textures, the frame buffers and primitives, the
 * mesh drawers, the visibility lists, the world and model drawers, the
 * quads, fades, model loading and object slots, the HUD and the menu text
 * and screens, 0x80016878..0x800339c4; config/units.toml lists its sources
 * in link order, from this file through game/gfx/tim.c. Retail writes the
 * constants of quad, model_draw, model_load and the UI (0x80011000) before
 * the switch tables of texanim, the world object passes and the UI, each
 * table 8-aligned relative to 0x80011000: the order cc1 gives one -G8
 * object's read-only data. A later source also uses an earlier one's
 * statics: the text clip window (ui/text.c -> save/card_screen_draw.c).
 * Macros several sources use live in private headers: OPAQUE in
 * <game/gfx/quad_local.h>, PART_VERTEX in <game/world/world_draw_local.h>,
 * NEW_PRIM and NEW_PRIM_NEXT in <game/ui/prim_local.h>. The lighting and the
 * animation run that follow are objects of their own.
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

RODATA(0x80011000, 0x4a8)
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
static u32 DAT_80087eec[2] __attribute__((unused)) = {0, 0};
