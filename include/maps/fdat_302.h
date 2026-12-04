/*
 * FDAT_302.BIN's own declarations (src/maps/302_void/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_302_H
#define ST_FDAT_302_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/302_void/step_creature.c */
void map_shift_player_and_creatures(int up);
void map_warp_player(void);
void map_set_block_zones(u8 zone);
void map_transform_creature(void);

#endif
