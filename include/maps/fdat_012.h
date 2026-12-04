/*
 * FDAT_012.BIN's own declarations (src/maps/012_cursed_region/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_012_H
#define ST_FDAT_012_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/012_cursed_region/approach_trigger.c */
void map_trigger_on_approach(Creature *e);
void map_mark_scene_done(void);

/* src/maps/012_cursed_region/falling_creature.c */
void map_step_falling_creature(Creature *e);

/* src/maps/012_cursed_region/map.c */
void map_remove_fallen_creature(void);

/* src/maps/012_cursed_region/start_creature_fall.c */
void map_start_creature_fall(Creature *e);

/* src/maps/012_cursed_region/use_item.c */
void map_use_item_remove_fallen(short id);

/* Overlay words one unit defines and a later unit reads. */
extern int fdat_801edfac; /* src/maps/012_cursed_region/map.c */

#endif
