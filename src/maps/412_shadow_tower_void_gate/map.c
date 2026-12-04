/*
 * FDAT_412.BIN: the map's handlers. Part of object fdat_412.main, after the
 * shared creature_scenes.c.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/cd/cd.h>
#include <game/anim/anim.h>
#include <game/sound/sound.h>
#include <game/ui/hud.h>
#include <game/sound/xa.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <game/menu/menu.h>

/* Removes table B entry 21, the warp to the Void, once flag 39 (word 1, bit 7)
 * is set. FDAT_302.BIN map_update_events sets it with the ending request, so
 * the flag means the game was cleared. */
ADDRESS(0x801ed4a0, 0x2c)
void map_restore_progress(void)
{
    AreaObject *b = &vis_table_b.entries[21];

    if (game_progress.event_flags2.bit.f7)
        b->kind = OBJECT_KIND_NONE;
}
