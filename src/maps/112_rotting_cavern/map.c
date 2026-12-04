/*
 * FDAT_112.BIN: the map's handlers. Part of object fdat_112.main, after the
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
#include <game/core/data.h>
#include <game/ui/hud.h>
#include <game/sound/xa.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <game/menu/menu.h>

/* Sets up the area: table C item 7, and table A entry 48 by flags 14 and 7
 * and the count of item 303. */
ADDRESS(0x801ed4a0, 0x8c)
void map_restore_progress(void)
{
    Creature *e;

    vis_table_c.entries[7].state = GROUND_ITEM_HIDDEN;
    e = &vis_table_a.entries[48];
    if (game_progress.event_flags.bit.f14 == 1 || inventory.counts[303].count == 1)
        e->state = CREATURE_STATE_GONE;
    if (game_progress.event_flags.bit.f7 == 1) {
        e->status.bytes[3] = 0;
        e->flags &= ~CREATURE_FLAG_TALKS;
    } else {
        e->status.bytes[3] = 2;
    }
}
