/*
 * FDAT_122.BIN's own declarations (src/maps/122_quaking_cavern/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_122_H
#define ST_FDAT_122_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/122_quaking_cavern/creature_group.c */
void map_spawn_creature_group(void);
void map_restart_script_on_block(Creature *e);

/* Overlay words one unit defines and a later unit reads. */
extern int fdat_801ed938; /* src/maps/122_quaking_cavern/map.c */

#endif
