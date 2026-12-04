/*
 * ST.EXE area ids (area_state.area, area_request_load, viewer.save_point.area,
 * lighting.area_mode[] and game_progress's per-area arrays). FDAT.T member
 * area * 10 + 2 is the area's overlay (area_load_update), so
 * src/maps/NNN_<name>/ is area NNN / 10. Names follow the area's STAT.T
 * member 0 name (MSG_AREA_NAMES + area); the shops (44..47) have no name
 * message and are named for what they run. Ids not listed stay numeric.
 */
#ifndef ST_AREA_IDS_H
#define ST_AREA_IDS_H

#define AREA_SHADOW_TOWER_START 0      /* "shadow tower": a new game starts here */
#define AREA_CURSED_REGION 1
#define AREA_FALSE_EYE_AREA 2
#define AREA_PHOENIX_CAVE 3
#define AREA_SOLITARY_REGION 4
#define AREA_HIDDEN_REGION 5
#define AREA_FORGOTTEN_REGION 6
#define AREA_BEWILDERMENT_DOMAIN 8
#define AREA_GLOOMY_DOMAIN 9
#define AREA_IMPURE_POOL_AREA 10
#define AREA_ROTTING_CAVERN 11
#define AREA_QUAKING_CAVERN 12
#define AREA_WORSHIP_DOMAIN 13
#define AREA_LINGERING_CURSE_LAYER 14
#define AREA_FALSE_PIT_CAVERN 15
#define AREA_SCREECHING_AREA 17
#define AREA_ASHEN_CAVERN 18
#define AREA_BURNING_CAVERN 20
#define AREA_SUNKEN_RIVER_AREA 21
#define AREA_GATE_OF_THE_DEAD 23
#define AREA_MOLTEN_CAVERN 24
#define AREA_DARK_CASTLE_LAYER 25
#define AREA_UNDEAD_LAYER 26
#define AREA_POISONOUS_CAVERN 27
#define AREA_STONE_CAVERN 28
#define AREA_VOID 30
#define AREA_WATERY_LABYRINTH_AREA 32
#define AREA_HOSTILE_ROCK_CAVERN 33
#define AREA_WHITE_RAIN_AREA 37
#define AREA_DREAM_DOMAIN 38
#define AREA_SHADOW_TOWER_FIRE_WATER 40 /* "shadow tower" */
#define AREA_SHADOW_TOWER_VOID_GATE 41  /* "shadow tower" */
#define AREA_SHOP_BUY 44                /* the first shop area: no status HUD, no entry fade */
#define AREA_SHOP_HEALING_POTION 45
#define AREA_SHOP_MAGIC_POTION 46
#define AREA_SHOP_REPAIR 47
#define AREAS 48                        /* game_progress.area_kills/areas_visited, lighting.area_mode */
#define AREA_NONE 99                    /* area_state.loaded_area: nothing loaded, forces a reload */
#define AREA_KEEP 0xff                  /* an area_request_load argument: keep what is loaded */

#endif
