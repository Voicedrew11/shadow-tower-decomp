/*
 * FDAT_332.BIN's own declarations (src/maps/332_hostile_rock_cavern/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_332_H
#define ST_FDAT_332_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/332_hostile_rock_cavern/kill_open_warp.c */
void map_kill_creature_open_warp(void);

/* Overlay words one unit defines and a later unit reads. */
extern int fdat_801edb3c; /* src/maps/332_hostile_rock_cavern/map.c */

#endif
