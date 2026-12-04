/*
 * ST.EXE item ids (ItemType, GroundItem.item, inventory.counts, game/world/vis.h)
 * the code tests by number. Named after STAT.T member 3, the item names;
 * only ids whose own behaviour the code shows are listed.
 */
#ifndef ST_ITEM_IDS_H
#define ST_ITEM_IDS_H

#define ITEM_TYPES 314           /* item ids 0..313: inventory.counts, vis_table_c.types */
#define ITEM_CUNES 266           /* the money the shops take (shop_run) */
#define ITEM_SACRED_FEATHER 270  /* item_use: warps back to the save point */
#define ITEM_DIVINE_SYMBOL 288   /* item_use lifts STATUS_CURSED: callers recompute the stats */

#endif
