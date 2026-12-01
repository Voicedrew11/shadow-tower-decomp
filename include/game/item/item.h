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

AreaObject *creature_alloc_object(Creature *e, int id);
int item_is_held(int id);
int item_take(int id);
int item_add(int id);
/* player_examine is declared in game/player/player.h. */
/* Uses item `id`, leaving the result in game_progress.item_use_result (src/game/item/item_use.c;
 * src/game/menu/use_item.c's item page calls it). */
void item_use(int id);

#endif
