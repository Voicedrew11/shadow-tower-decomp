/*
 * FDAT_242.BIN's own declarations (src/maps/242_molten_cavern/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_242_H
#define ST_FDAT_242_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/242_molten_cavern/map.c */
void map_use_item_advance_scene(short id);

/* src/maps/242_molten_cavern/step_creature.c */
void map_wind_down_texanims(void);
void map_move_texture_pages(void);

/* Overlay words one unit defines and a later unit reads. */
extern int fdat_801ee0b4; /* src/maps/242_molten_cavern/map.c */
extern int fdat_801ee0b8; /* src/maps/242_molten_cavern/map.c */
extern int fdat_801ee0bc; /* src/maps/242_molten_cavern/map.c */

#endif
