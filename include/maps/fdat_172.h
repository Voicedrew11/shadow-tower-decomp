/*
 * FDAT_172.BIN's own declarations (src/maps/172_screeching_area/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_172_H
#define ST_FDAT_172_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/172_screeching_area/map.c */
void map_slide_ground_item(void);
void creatures_restart_fade_in(void);

#endif
