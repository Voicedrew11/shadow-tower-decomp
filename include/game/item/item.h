/*
 * ST.EXE item counts, the examine action and item use (src/game/item/item.c,
 * src/game/creature/creature_object.c). Field names stay address-derived.
 */
#ifndef ST_ITEM_H
#define ST_ITEM_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/world/vis.h>

int item_is_held(int id);
int item_take(int id);
int item_add(int id);
/* player_examine is declared in game/player/player.h. */
/* Uses item `id`, leaving the result in game_progress.item_use_result (src/game/item/item_use.c;
 * src/game/menu/use_item.c's item page calls it). */
void item_use(int id);

/* src/game/item/ground_item.c */
void ground_items_clear(void);
void item_model_slots_clear(void);
int item_is_uncollected(int id);
void item_record_pickup(u16 *id);
void ground_item_remove(GroundItem *c);
void ground_items_load(GroundItemFileEntry *src);
int ground_item_find_in_reach(CollisionRequest *req, int unused);
void ground_item_pick_up(GroundItem *c, int forced);
void ground_items_update(void);

/* src/game/item/item.c: the examine action. */
void player_examine(long *pos, SVECTOR *rot);

/* src/game/item/item_counts.c */
void item_counts_clear(void);

#endif
