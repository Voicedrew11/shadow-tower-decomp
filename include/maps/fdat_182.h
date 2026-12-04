/*
 * FDAT_182.BIN's own declarations (src/maps/182_ashen_cavern/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_182_H
#define ST_FDAT_182_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/182_ashen_cavern/map.c */
void map_reset_scene_state(void);
void map_use_item_request_warp(short id);

/* src/maps/182_ashen_cavern/warp_player.c */
void map_warp_player(int gate);

/* Overlay words one unit defines and a later unit reads. */
extern int fdat_801edc50; /* src/maps/182_ashen_cavern/map.c */
extern int fdat_801edc54; /* src/maps/182_ashen_cavern/warp_player.c */

#endif
