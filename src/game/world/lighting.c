/*
 * Lighting environments: the defaults, the light matrices, the blends of
 * matrices, colours, back colour and depth-cue ranges, the environment grid
 * and selection, and lighting_update, which picks and blends the current
 * environment each frame.
 * ST.EXE object st.lighting.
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
#include <game/math/math.h>
#include <game/area/area_ids.h>

/* Fills the environments from the defaults. */
ADDRESS(0x80032058, 0x114)
void lighting_load_defaults(void)
{
    StLightInit *init = lighting_defaults;
    StLight *light = lighting.light;
    int i = 64;

    while (i--) {
        light->color = init->color;
        light->light[0] = init->light;
        light->back = init->back;
        light->depth_cue_near = init->depth_cue_near;
        light->depth_cue_far = init->depth_cue_far;
        init++;
        light++;
    }
    lighting.rebuild_matrices = 1;
}

/* Derives every environment's light matrices 0..3 from matrix 0. */
ADDRESS(0x8003216c, 0xa4)
void lighting_build_matrices(void)
{
    StLight *light;
    int i;

    if (lighting.rebuild_matrices) {
        light = lighting.light;
        i = 64;
        while (i--) {
            lighting_quarter_turn_matrix(light, &light->light[0], 0);
            lighting_quarter_turn_matrix(light, &light->light[1], 1);
            lighting_quarter_turn_matrix(light, &light->light[2], 2);
            lighting_quarter_turn_matrix(light, &light->light[3], 3);
            light++;
        }
        lighting.rebuild_matrices = 0;
    }
}

ADDRESS(0x80032210, 0x34)
void lighting_blend_matrix(StLightInit *init, StLight *light, short t)
{
    matrix_lerp(&light->light[0], &init->light, &light->light[0], t);
}

ADDRESS(0x80032244, 0x38)
void lighting_blend_color(StLightInit *init, StLight *light, short t)
{
    matrix_lerp(&light->color, &init->color, &light->color, t);
}

ADDRESS(0x8003227c, 0x7c)
void lighting_blend_back(StLightInit *init, StLight *light, short t)
{
    light->back.r = math_lerp(light->back.r, init->back.r, t);
    light->back.g = math_lerp(light->back.g, init->back.g, t);
    light->back.b = math_lerp(light->back.b, init->back.b, t);
}

/* Blends depth_cue_near, keeping depth_cue_far at least 4096 beyond it. */
ADDRESS(0x800322f8, 0x60)
void lighting_blend_near(StLightInit *init, StLight *light, short t)
{
    light->depth_cue_near = math_lerp(light->depth_cue_near, init->depth_cue_near, t);
    if (light->depth_cue_near > light->depth_cue_far - 4096)
        light->depth_cue_far = light->depth_cue_near + 4096;
}

/* Blends depth_cue_far, keeping depth_cue_near at least 4096 below it. */
ADDRESS(0x80032358, 0x60)
void lighting_blend_far(StLightInit *init, StLight *light, short t)
{
    light->depth_cue_far = math_lerp(light->depth_cue_far, init->depth_cue_far, t);
    if (light->depth_cue_far < light->depth_cue_near + 4096)
        light->depth_cue_near = light->depth_cue_far - 4096;
}

/*
 * Blends the parts of `init` that `flags` selects into the first 48
 * environments: 1 matrix 0, 2 the colour matrix, 4 the back colour,
 * 8 depth_cue_near, 0x10 depth_cue_far.
 */
ADDRESS(0x800323b8, 0x178)
void lighting_blend(int flags, StLightInit *init, short t)
{
    StLight *light;
    int i;

    if (flags & 1) {
        light = lighting.light;
        for (i = 0; i < 48; i++) {
            lighting_blend_matrix(init, light, t);
            light++;
        }
        lighting.rebuild_matrices = 1;
    }
    if (flags & 2) {
        light = lighting.light;
        for (i = 0; i < 48; i++) {
            lighting_blend_color(init, light, t);
            light++;
        }
    }
    if (flags & 4) {
        light = lighting.light;
        for (i = 0; i < 48; i++) {
            lighting_blend_back(init, light, t);
            light++;
        }
    }
    if (flags & 8) {
        light = lighting.light;
        for (i = 0; i < 48; i++) {
            lighting_blend_near(init, light, t);
            light++;
        }
    }
    if (flags & 0x10) {
        light = lighting.light;
        for (i = 0; i < 48; i++) {
            lighting_blend_far(init, light, t);
            light++;
        }
    }
}

/* Blends a back colour (no part when any component is 255) and the two
 * depth-cue depths (none when 0xffff) into the environments. */
ADDRESS(0x80032530, 0x94)
#ifndef __cplusplus
void lighting_blend_back_ranges(r, g, b, depth_cue_near, depth_cue_far, t)
u8 r;
u8 g;
u8 b;
int depth_cue_near;
int depth_cue_far;
short t;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void lighting_blend_back_ranges(int r, int g, int b, int depth_cue_near, int depth_cue_far, int t)
#endif
{
    StLightInit init;
    int flags = 0;

    if (r != 255 && g != 255 && b != 255) {
        flags = 4;
        init.back.r = r;
        init.back.g = g;
        init.back.b = b;
    }
    if (depth_cue_near != 0xffff) {
        init.depth_cue_near = depth_cue_near;
        flags |= 8;
    }
    if (depth_cue_far != 0xffff) {
        init.depth_cue_far = depth_cue_far;
        flags |= 0x10;
    }
    lighting_blend(flags, &init, t);
}

/* Blends a colour matrix and a light matrix (none when any element is
 * 0x7fff) into the environments. */
ADDRESS(0x800325c4, 0x1b0)
void lighting_blend_matrices(StLightMatrix color, StLightMatrix matrix, short t)
{
    StLightInit init;
    int flags = 0;

    if (color.m[0][0] != 0x7fff && color.m[1][0] != 0x7fff && color.m[2][0] != 0x7fff &&
        color.m[0][1] != 0x7fff && color.m[1][1] != 0x7fff && color.m[2][1] != 0x7fff &&
        color.m[0][2] != 0x7fff && color.m[1][2] != 0x7fff && color.m[2][2] != 0x7fff) {
        flags = 2;
        init.color.m[0][0] = color.m[0][0];
        init.color.m[1][0] = color.m[1][0];
        init.color.m[2][0] = color.m[2][0];
        init.color.m[0][1] = color.m[0][1];
        init.color.m[1][1] = color.m[1][1];
        init.color.m[2][1] = color.m[2][1];
        init.color.m[0][2] = color.m[0][2];
        init.color.m[1][2] = color.m[1][2];
        init.color.m[2][2] = color.m[2][2];
    }
    if (matrix.m[0][0] != 0x7fff && matrix.m[0][1] != 0x7fff && matrix.m[0][2] != 0x7fff &&
        matrix.m[1][0] != 0x7fff && matrix.m[1][1] != 0x7fff && matrix.m[1][2] != 0x7fff &&
        matrix.m[2][0] != 0x7fff && matrix.m[2][1] != 0x7fff && matrix.m[2][2] != 0x7fff) {
        flags |= 1;
        init.light.m[0][0] = matrix.m[0][0];
        init.light.m[0][1] = matrix.m[0][1];
        init.light.m[0][2] = matrix.m[0][2];
        init.light.m[1][0] = matrix.m[1][0];
        init.light.m[1][1] = matrix.m[1][1];
        init.light.m[1][2] = matrix.m[1][2];
        init.light.m[2][0] = matrix.m[2][0];
        init.light.m[2][1] = matrix.m[2][1];
        init.light.m[2][2] = matrix.m[2][2];
    }
    lighting_blend(flags, &init, t);
}

/* The grid environment of the lowest row flag (0x10..0x80) and the lowest
 * column flag (1..4). */
ADDRESS(0x80032774, 0x8c)
#ifndef __cplusplus
int lighting_grid_index(flags)
u8 flags;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
int lighting_grid_index(int flags)
#endif
{
    int row = 0;
    int column = 0;

    if (flags & 0x10)
        row = 0;
    else if (flags & 0x20)
        row = 1;
    else if (flags & 0x40)
        row = 2;
    else if (flags & 0x80)
        row = 3;
    if (flags & 1)
        column = 0;
    else if (flags & 2)
        column = 1;
    else if (flags & 4)
        column = 2;
    return row * 3 + column;
}

/*
 * Selects the environment of the row and column flags. Without `blend` it
 * only records the selection; with it the current environment becomes the
 * blend start and lighting_update blends toward the selection.
 */
ADDRESS(0x80032800, 0x86c)
#ifndef __cplusplus
void lighting_select(rows, columns, blend)
u8 rows;
u8 columns;
int blend;
#else
/* C++ has no old-style definitions: its view takes the promoted types
 * (C keeps the old-style form, which retail's register allocation needs). */
void lighting_select(int rows, int columns, int blend)
#endif
{
    int row;
    int column;
    u8 bits;
    u8 flags;

    row = 0;
    for (bits = rows; !(bits & 0x10); row++)
        bits >>= 1;
    column = 0;
    for (bits = columns; !(bits & 1); column++)
        bits >>= 1;
    world_state.next_render_mode = rows | columns;
    if (!blend) {
        world_state.render_mode = rows | columns;
        world_state.selected_light = row * 3 + column;
        return;
    }
    if (!(world_state.light_blend & 0x80)) {
        if (MESH_MODE & MESH_TINT_A) {
            if (MESH_MODE & MESH_TINT_SLOW)
                *world_state.light = lighting.light[12];
            else if (world_state.render_mode & 0x20)
                *world_state.light = lighting.light[13];
            else if (world_state.render_mode & 0x40)
                *world_state.light = lighting.light[15];
            else if (world_state.render_mode & 0x80)
                *world_state.light = lighting.light[17];
        } else if (MESH_MODE & MESH_TINT_B) {
            if (world_state.render_mode & 0x20)
                *world_state.light = lighting.light[14];
            else if (world_state.render_mode & 0x40)
                *world_state.light = lighting.light[16];
            else if (world_state.render_mode & 0x80)
                *world_state.light = lighting.light[18];
        } else {
            *world_state.light = lighting.light[lighting_grid_index(world_state.render_mode)];
        }
    }
    world_state.selected_light = row * 3 + column;
    world_state.light_to = &lighting.light[world_state.selected_light];
    flags = world_state.next_render_mode;
    if (flags & 2) {
        if (flags & 0x10)
            world_state.light_to = &lighting.light[12];
        else if (flags & 0x20)
            world_state.light_to = &lighting.light[13];
        else if (flags & 0x40)
            world_state.light_to = &lighting.light[15];
        else if (flags & 0x80)
            world_state.light_to = &lighting.light[17];
    } else if (flags & 4) {
        if (flags & 0x20)
            world_state.light_to = &lighting.light[14];
        else if (flags & 0x40)
            world_state.light_to = &lighting.light[16];
        else if (flags & 0x80)
            world_state.light_to = &lighting.light[18];
    }
    *world_state.light_from = *world_state.light;
    world_state.render_mode = 0;
    world_state.light_blend = 0x80;
}

/* Points the current and blend-start environments at their table slots
 * and selects the current area's environment without blending. */
ADDRESS(0x8003306c, 0x84)
void lighting_start(void)
{
    u8 mode;

    world_state.light = &lighting.light[43];
    world_state.light_from = &lighting.light[44];
    lighting.row_request = 0;
    lighting.rows = 0;
    lighting.column_request = 0;
    lighting.columns = 0;
    lighting.row_request = 0;
    lighting.column_request = 0;
    lighting.last_area = 0;
    mode = lighting.area_mode[area_state.area];
    lighting_select(mode & 0xf0, mode & 0xf, 0);
}

ADDRESS(0x800330f0, 0x20)
void lighting_clear_requests(void)
{
    lighting.force_first_column = 0;
    lighting.row_request = 0;
    lighting.column_request = 0;
    lighting.rows = 0;
    lighting.columns = 0;
}

/* An environment field blended from light_from to light_to by t / 64 with
 * weight w for the start (unsigned for the colours, signed for the
 * ranges). */
#define LIGHT_BLEND(field, w) \
    ((world_state.light_from->field * (w) + world_state.light_to->field * t) >> 6)

/*
 * Per frame: picks the row and column flags for the current area and
 * state, starts a blend when they change and advances the blend of the
 * current environment over 64 steps.
 */
ADDRESS(0x80033110, 0x8b4)
void lighting_update(void)
{
    u8 mode;
    u8 columns;
    int rows;
    u8 t;
    u32 s;

    mode = lighting.area_mode[area_state.area];
    columns = mode & 0xf;
    rows = mode & 0xf0;
    if (area_state.area == AREA_DARK_CASTLE_LAYER || area_state.area == AREA_UNDEAD_LAYER ||
        area_state.area == AREA_LINGERING_CURSE_LAYER || area_state.area == AREA_GATE_OF_THE_DEAD) {
        lighting.force_first_column = 0;
        lighting.row_request &= ~0x20;
    }
    if (viewer.equipment_light < 0) {
        lighting.column_request |= 1;
        lighting.row_request |= 4;
    } else if (viewer.equipment_light > 0) {
        lighting.column_request |= 1;
        lighting.row_request |= 0x10;
    }
    if (lighting.paused == 1)
        return;
    if (lighting.paused == 2) {
        lighting.paused = 0;
        return;
    }
    if (area_state.area != lighting.last_area) {
        lighting.entry_step = 1;
        lighting.last_area = area_state.area;
        world_state.light_blend = 0;
    }
    if (lighting.entry_step == 2 && viewer.state == VIEWER_STATE_SHOP) {
        lighting.column_request = 0;
        lighting.row_request = 0;
    }
    if (lighting.force_first_column) {
        columns = 1;
        lighting.force_first_column = 0;
    } else if (lighting.area_mode[area_state.area] == 17) {
        columns = 1;
    } else if ((columns | lighting.column_request) & 4) {
        columns = 4;
    } else if ((columns | lighting.column_request) & 2) {
        columns = 2;
    } else {
        columns = 1;
    }
    if (lighting.row_request) {
        if (lighting.row_request & 0xe0)
            rows = 16;
        else if (lighting.row_request & 0xf)
            rows = 64;
        else if (lighting.area_mode[area_state.area] & 0x10)
            rows = 16;
        else
            rows = 32;
    }
    if (columns != lighting.columns || rows != lighting.rows) {
        if (lighting.entry_step == 2) {
            lighting_select(rows, columns, 0);
            lighting.columns = columns;
            lighting.rows = rows;
        } else if (lighting.entry_step == 0) {
            lighting_select(rows, columns, 1);
            lighting.columns = columns;
            lighting.rows = rows;
        }
    }
    if (lighting.entry_step == 1 && (short)area_state.load_step >= 7)
        lighting.entry_step = 2;
    else if (lighting.entry_step == 2)
        lighting.entry_step = 0;
    lighting.row_request = 0;
    lighting.column_request = 0;
    if (world_state.light_blend & 0x80) {
        t = world_state.light_blend & 0x7f;
        if (t >= 64) {
            world_state.light_blend = 0;
            world_state.render_mode = world_state.next_render_mode;
            *world_state.light = lighting.light[world_state.selected_light];
        }
        world_state.light->depth_cue_near = LIGHT_BLEND(depth_cue_near, 64 - t);
        world_state.light->depth_cue_far = LIGHT_BLEND(depth_cue_far, 64 - t);
        s = 64 - t;
        world_state.light->color.m[0][0] = LIGHT_BLEND(color.m[0][0], s);
        world_state.light->color.m[0][1] = LIGHT_BLEND(color.m[0][1], s);
        world_state.light->color.m[0][2] = LIGHT_BLEND(color.m[0][2], s);
        world_state.light->color.m[1][0] = LIGHT_BLEND(color.m[1][0], s);
        world_state.light->color.m[1][1] = LIGHT_BLEND(color.m[1][1], s);
        world_state.light->color.m[1][2] = LIGHT_BLEND(color.m[1][2], s);
        world_state.light->color.m[2][0] = LIGHT_BLEND(color.m[2][0], s);
        world_state.light->color.m[2][1] = LIGHT_BLEND(color.m[2][1], s);
        world_state.light->color.m[2][2] = LIGHT_BLEND(color.m[2][2], s);
        world_state.light->back.r = LIGHT_BLEND(back.r, s);
        world_state.light->back.g = LIGHT_BLEND(back.g, s);
        world_state.light->back.b = LIGHT_BLEND(back.b, s);
        world_state.light_blend++;
    } else {
        *world_state.light = lighting.light[world_state.selected_light];
    }
    world_state.range_near = world_state.light->depth_cue_near - 1024;
    world_state.range_mid = 4096;
}
