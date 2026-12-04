/*
 * FDAT_272.BIN's own declarations (src/maps/272_poisonous_cavern/), for the
 * overlay's other files and its handler table (header.c); the handlers
 * several overlays define with one type are in maps/fdat.h.
 */
#ifndef ST_FDAT_272_H
#define ST_FDAT_272_H

#include <kf/lib/types.h>
#include <game/world/vis.h>

/* src/maps/272_poisonous_cavern/map.c */
void map_object_take_equipment(void);
void map_take_equipment_raise_object(void);
void map_play_two_creature_scripts(void);
void map_talk_then_remove_creatures(void);
void map_start_creature_pair_scene(void);
void map_slide_ground_item(void);
void map_open_object(void);
void map_turn_view_during_script(void);
void map_walk_creature_off(void);
void map_fade_palette_row(void);

#endif
