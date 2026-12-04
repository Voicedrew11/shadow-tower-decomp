/*
 * FDAT_032.BIN: the map's handlers. Part of object fdat_032.main, after the
 * shared creature_scenes.c.
 */
#include <kf/lib/address.h>
#include <game/gfx/gfx.h>
#include <game/area/area_ids.h>
#include <LIBGPU.H>
#include <maps/fdat_032.h>

/* Starts the area's texture animation on the 64x64 page at (768, 0). */
ADDRESS(0x801ed4a8, 0x64)
void map_start_texanim(void) {
    RECT rect = { 768, 0, 64, 64 };

    texanim_clear_all();
    texanim_start(&rect, 0, 4, 2, AREA_PHOENIX_CAVE);
}
