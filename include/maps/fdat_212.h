/*
 * FDAT_212.BIN's own declarations (src/maps/212_sunken_river_area/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_212_H
#define ST_FDAT_212_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/212_sunken_river_area/map.c */
void map_use_key_on_object(int event);

/* src/maps/212_sunken_river_area/slide_ground_item.c */
void map_slide_ground_item(int which);

#endif
