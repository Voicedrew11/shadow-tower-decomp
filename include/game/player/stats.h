/*
 * ST.EXE player figure recomputation (player_total_attributes .. player_compute_derived_stats; the
 * band P side is src/game/player/player_stats.c). It works in the scratchpad block at
 * 0x1f800000 in a layout of its own: rows of fourteen figures. Only the
 * rows the reconstructed code reads are named. WIP.
 */
#ifndef ST_STATS_H
#define ST_STATS_H

#include <kf/lib/types.h>
#include <kf/lib/memory_layout.h>

typedef struct {
    u8 unk0[0x1ec];
    u16 attributes[14];  /* 0x1ec: copied to viewer.attributes */
    u16 attribute_bonuses[14]; /* 0x208: copied to viewer.attribute_bonuses */
} StatsScratch;

#define STATS_SCRATCH ((StatsScratch *)KF_SCRATCHPAD_ADDR)

void player_store_attributes(void);

/* src/game/player/player_stats.c */
void player_total_attributes(void);
void player_compute_derived_stats(int arg);

#endif
