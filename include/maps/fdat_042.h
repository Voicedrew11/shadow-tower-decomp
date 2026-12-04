/*
 * FDAT_042.BIN's own declarations (src/maps/042_solitary_region/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_042_H
#define ST_FDAT_042_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/042_solitary_region/rising_creature.c */
void map_spawn_rising_creature(void);

/* Overlay words one unit defines and a later unit reads. */
extern int fdat_801ed96c; /* src/maps/042_solitary_region/map.c */
extern int fdat_801ed970; /* src/maps/042_solitary_region/rising_creature.c */

#endif
