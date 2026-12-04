/*
 * FDAT_092.BIN's own declarations (src/maps/092_gloomy_domain/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_092_H
#define ST_FDAT_092_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/092_gloomy_domain/offer_item.c */
void map_play_creature_script(void);
void map_offer_item_at_player(void);

#endif
