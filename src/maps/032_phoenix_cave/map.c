/*
 * FDAT_032.BIN: the map's handlers. Part of object fdat_032.main, after the
 * shared creature_scenes.c.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/cd/cd.h>
#include <game/gfx/gfx.h>
#include <game/anim/anim.h>
#include <game/sound/sound.h>
#include <game/ui/hud.h>
#include <game/sound/xa.h>
#include <game/area/area_ids.h>
#include <maps/fdat.h>
#include <LIBGPU.H>
#include <maps/fdat_032.h>

/* Starts the area's texture animation on the 64x64 page at (768, 0). */
ADDRESS(0x801ed4a8, 0x64)
void map_start_texanim(void)
{
    RECT rect = {768, 0, 64, 64};

    texanim_clear_all();
    texanim_start(&rect, 0, 4, 2, AREA_PHOENIX_CAVE);
}
