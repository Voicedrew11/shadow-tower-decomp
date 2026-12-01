/*
 * FDAT_282.BIN as one translation unit (WIP module): its handler table,
 * the 21 functions every overlay starts with (src/maps/common/creature_actions.c,
 * creature_commands.c, creature_scenes.c), then its map handlers through the
 * shared creature_pick_move. One object, because creature_pick_move's switch table
 * is 8-aligned after creature_run_script_command's in the same read-only run.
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
#include <game/core/data.h>
#include <game/ui/hud.h>
#include <game/sound/xa.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <game/menu/menu.h>

void map_update_events();
void map_restore_progress();
void map_step_creature();
void map_object_hook_none();

const FdatHeader fdat_header = {
    0x21,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_object_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        creature_pick_move, map_step_creature, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
    },
    0x54,
};

#include "../common/creature_actions.c"
#include "../common/creature_commands.c"
#include "../common/creature_scenes.c"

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

#include "../common/creature_pick_move.c"
