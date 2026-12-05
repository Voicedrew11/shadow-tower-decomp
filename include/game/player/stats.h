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
#include <kf/lib/offsetof.h>
#include <game/menu/menu.h>

/* The two rows player_total_attributes leaves in MenuAttrScratch (its attributes and
 * attribute_bonuses), read back by player_store_attributes: placed by MenuAttrScratch's
 * own offsets, so a layout where its pointer member is wider still finds them. */
typedef struct {
    u8 unk0[offsetof(MenuAttrScratch, attributes)];
    u16 attributes[14]; /* 0x1ec: copied to viewer.attributes */
    u16 attribute_bonuses[14]; /* 0x208: copied to viewer.attribute_bonuses */
} StatsScratch;

KF_RETAIL_LAYOUT(StatsScratchAttributesAt0x1EC, offsetof(StatsScratch, attributes) == 0x1ec);
KF_LAYOUT(StatsScratchAttributesAreMenuAttrRow,
        offsetof(StatsScratch, attributes) == offsetof(MenuAttrScratch, attributes));
KF_LAYOUT(StatsScratchBonusesAreMenuAttrRow,
        offsetof(StatsScratch, attribute_bonuses) == offsetof(MenuAttrScratch, attribute_bonuses));

#define STATS_SCRATCH ((StatsScratch *)KF_SCRATCHPAD_ADDR)

void player_store_attributes(void);
/* src/game/player/player_stats.c */
void player_total_attributes(void);
void player_compute_derived_stats(int arg);
#endif
