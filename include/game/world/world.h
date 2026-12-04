/*
 * ST.EXE world rendering (src/game/world/render.c, world_draw_near.c,
 * world_draw_far.c) and the per-frame world update (src/game/world/world_frame.c).
 */
#ifndef ST_WORLD_H
#define ST_WORLD_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>

/* src/game/world/world_draw_far.c */
void world_draw(void);
void world_draw_ft3_far(VECTOR *trans);
void world_draw_ft4_far(VECTOR *trans);
void world_draw_gt3_far(VECTOR *trans);
void world_draw_gt4_far(VECTOR *trans);

/* src/game/world/world_draw_near.c */
void world_transform_parts(VECTOR *trans);
void world_project_parts(VECTOR *trans);
void world_ft3_tint_a(CVECTOR *rgb);
void world_ft3_tint_b(CVECTOR *rgb);
void world_draw_ft3_near(VECTOR *trans);
void world_ft4_tint_a(CVECTOR *rgb);
void world_ft4_tint_b(CVECTOR *rgb);
void world_draw_ft4_near(VECTOR *trans);
void world_gt3_tint_a(CVECTOR *rgb);
void world_gt3_tint_b(CVECTOR *rgb);
void world_draw_gt3_near(VECTOR *trans);
void world_gt4_tint_a(CVECTOR *rgb);
void world_gt4_tint_b(CVECTOR *rgb);
void world_draw_gt4_near(VECTOR *trans);

/* src/game/world/world_frame.c */
/*
 * Draws the HUD and the frame. Retail compiled st.objects and st.ground_item
 * without this prototype in scope: their calls see a function returning a
 * word (nothing reads the result, but v0 counts as used, which keeps it out
 * of reach of reload). Those units define ST_WORLD_RENDER_FRAME_OLD_STYLE
 * (config/units.toml) and see that view.
 */
#ifndef ST_WORLD_RENDER_FRAME_OLD_STYLE
void world_render_frame(VECTOR *pos, SVECTOR *rot);
#else
int world_render_frame(VECTOR *pos, SVECTOR *rot);
#endif
/* Returns int as far as its callers can tell: FDAT_272's map_turn_view_during_script only
 * matches when this call has a value (reload then keeps v0 free). Nothing
 * uses the result. */
int world_run_frame(VECTOR *pos, SVECTOR *rot, int arg);
void gfx_store_screen(void);
void gfx_restore_buffers(void);

#endif
