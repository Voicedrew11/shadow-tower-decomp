/*
 * FDAT_282.BIN: the map's handlers. Part of object fdat_282.main, after the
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

void map_open_object_drop_item(void);

/* Opens door 26 of table B unless it is already open. */
ADDRESS(0x801ed4a0, 0x48)
void map_update_events(void)
{
    AreaObject *door = &vis_table_b.entries[26];

    if (door->examined != 0 && door->state != 0xff)
        map_open_object_drop_item();
}

/* Sets up the area: table C item 2 and table A entries 48..50. */
ADDRESS(0x801ed4e8, 0x78)
void map_restore_progress(void)
{
    Creature *a48 = &vis_table_a.entries[48];
    Creature *a50 = &vis_table_a.entries[50];
    GroundItem *item;
    CreatureType *r;
    Creature *a49;

    r = &vis_table_a.types[vis_table_a.entries[19].type];
    item = &vis_table_c.entries[2];
    a49 = &vis_table_a.entries[49];

    if (vis_table_b.entries[26].state != 0xff)
        item->state = GROUND_ITEM_HIDDEN;
    a49->status.bytes[3] = 2;
    a50->status.bytes[3] = 2;
    a48->status.bytes[3] = 2;
    game_progress.talk_counts[r->talk_id] = 3;
}
