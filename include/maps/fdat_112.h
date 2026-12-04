/*
 * FDAT_112.BIN's own declarations (src/maps/112_rotting_cavern/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_112_H
#define ST_FDAT_112_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/112_rotting_cavern/leaving_creature.c */
void map_step_leaving_creature(Creature *e);

#endif
