/*
 * FDAT_012.BIN: handlers in the middle of its run (WIP module; a unit of its
 * own until its neighbours in the run are exact).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <game/creature/creature.h>
#include <maps/fdat_012.h>

/* When item 0x10e is used, removes table A entry 48 (creature_despawn)
 * unless it is in state 3. */
ADDRESS(0x801ed9e0, 0x58)
void map_use_item_remove_fallen(short id)
{
    Creature *e = &vis_table_a.entries[48];

    if (id == ITEM_SACRED_FEATHER && e->status.bytes[0] != 0 && e->state != CREATURE_STATE_GONE)
        creature_despawn(e);
}
