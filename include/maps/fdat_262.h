/*
 * FDAT_262.BIN's own declarations (src/maps/262_undead_layer/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_262_H
#define ST_FDAT_262_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/262_undead_layer/map.c */
void map_slide_ground_item(int which);
void map_redrop_ground_item(int which);

#endif
