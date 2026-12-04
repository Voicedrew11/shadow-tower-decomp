/*
 * FDAT_012.BIN: the map's handlers. Part of object fdat_012.main, after the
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
#include <game/creature/creature.h>
#include <maps/fdat_012.h>

/* The scene state: 0 idle, 1 armed, 2 played, 3 done (flag 0 set). */
DATA(0x801edfac, 0x4, ".bss")
int fdat_801edfac;

/* Removes table A entry 48 (creature_despawn) when it is in use but not active. */
ADDRESS(0x801ed4a0, 0x48)
void map_remove_fallen_creature(void)
{
    Creature *e = &vis_table_a.entries[48];

    if (e->status.bytes[0] != 0 && e->state == CREATURE_STATE_WAITING)
        creature_despawn(e);
}

/* Sets up the area: the scene state from flag 0, entry 48's range bits. */
ADDRESS(0x801ed4e8, 0x40)
void map_restore_progress(void)
{
    Creature *e = &vis_table_a.entries[48];

    if (game_progress.event_flags.bit.f0)
        fdat_801edfac = 3;
    else
        fdat_801edfac = 0;
    e->status.bytes[3] = 2;
}
