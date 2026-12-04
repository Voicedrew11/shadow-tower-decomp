/*
 * FDAT_282.BIN's own declarations (src/maps/282_stone_cavern/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_282_H
#define ST_FDAT_282_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/282_stone_cavern/doors.c */
void map_open_object_drop_item(void);
void map_talk_then_open_door(int id);
void map_open_door_then_play_script(void);

#endif
