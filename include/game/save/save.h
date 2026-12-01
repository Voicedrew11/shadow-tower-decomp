/*
 * ST.EXE progress state: new-game defaults, the per-area snapshots of the
 * entry tables and the save-data image (src/game/save/save.c). Field names stay
 * address-derived.
 */
#ifndef ST_SAVE_H
#define ST_SAVE_H

#include <kf/lib/types.h>
#include <kf/lib/offsetof.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/menu/menu.h>
#include <game/player/equip_slots.h>

/* One table C slot (entries[32..63]) as saved. */
typedef struct {
    u16 item;
    u16 block;
    s32 position[3];     /* 0x04: position */
    u16 rotation[3];     /* 0x10: rotation */
    u8 state;
    u8 area;
} StSaveGroundItem;

/* Five bytes copied as one block (area_state.loaded_area..unk8). */
typedef struct {
    u8 unk[5];
} StBytes5;

/* area_state as the save code addresses it: bytes 4..8 as one block. */
typedef struct {
    u8 unk0[4];
    StBytes5 loaded_ids;
} StAreaBytes;

/* Fourteen bytes copied as one halfword-aligned block. */
typedef struct {
    u16 unk[7];
} StHalves7;

/* Save 0x18bc..0x1ce4: the inventory, equipment and versus block. VS.EXE
 * addresses it as one unit for each of its two players' saves
 * (item_request_any_available, match_award_requested_item); item ids
 * 0..265 index the byte arrays, which ST copies as 0x4f words. */
typedef struct {
    u32 creature_killed_bits[5]; /* 0x000: game_progress.creature_kind_bits[1]; VS: the creatures a player owns */
    u8 items_lost[0x13c];  /* 0x014: game_progress.vs_items_lost: items lost in a versus match */
    u8 inventory_counts[0x13c]; /* 0x150: the Inventory.counts bytes */
    u32 placed_bits[10]; /* 0x28c: vis_table_c.placed_bits */
    u16 equipment[21];   /* 0x2b4: the 21 equipment slots (game/player/equip_slots.h) */
    u8 unk2DE[2];
    s32 lineup[3];       /* 0x2e0: game_progress.vs_lineup: the VS team (VsLineup.slot, card_screen_run) */
    u8 item_durability[314]; /* 0x2ec: each ItemType's durability */
    u8 unk426[2];
} StSaveVersus;

typedef char StSaveVersusInventoryAt0x150[offsetof(StSaveVersus, inventory_counts) == 0x150 ? 1 : -1];
typedef char StSaveVersusEquipmentAt0x2B4[offsetof(StSaveVersus, equipment) == 0x2b4 ? 1 : -1];
typedef char StSaveVersusDurabilityAt0x2EC[offsetof(StSaveVersus, item_durability) == 0x2ec ? 1 : -1];
typedef char StSaveVersusSize[sizeof(StSaveVersus) == 0x428 ? 1 : -1];

/* The save-data image save_pack_data fills and save_unpack_data reads. */
typedef struct {
    u32 save_id;         /* 0x0000: game_progress.save_id; VS compares the card file's first word */
    u8 loaded_ids[5];    /* 0x0004: area_state.loaded_area..unk8 */
    u8 unk9[3];
    u32 creatures_gone[0x60]; /* 0x000c: game_progress.creatures_gone */
    u32 ground_items_gone[0x30];
    u32 objects_removed[0x180];
    u32 objects_unlocked[0x180];
    u32 objects_finished[0x180];
    EventFlags event_flags[2]; /* 0x144c: game_progress.event_flags, event_flags2 */
    u32 talk_counts[12];
    u32 areas_visited[12];
    u32 creature_seen_bits[5];
    u8 ground_item_counts[4]; /* 0x14c8: vis_table_c.ground_item_counts[2..5] */
    u32 collected_bits[9]; /* 0x14cc: vis_table_c.collected_bits */
    StSaveGroundItem ground_items[32]; /* 0x14f0: table C entries 32..63 */
    u32 status_flags;    /* 0x17f0: viewer fields */
    s32 play_seconds;
    u16 hp;
    u16 mp;
    u16 sp_total;
    u16 creatures_killed;
    u8 unk1800;
    u8 cunes_found;
    u8 items_found;      /* 0x1802: VS: the header count + 1 for a newly won item (match_award_requested_item) */
    u8 unk1803;
    s16 attributes[14];
    s16 attribute_bonuses[14];
    u16 base_attributes[14];
    VECTOR position;     /* 0x1858: viewer position */
    SVECTOR view_rot;    /* 0x1868: viewer rotation (viewer.view_rot) */
    u32 save_point[3];
    s16 status_timers[13][2];
    u8 wear[3];
    u8 unk18B3;
    u8 settings[6];      /* 0x18b4: settings (game_settings) */
    u8 unk18BA[2];
    StSaveVersus versus; /* 0x18bc: the block VS.EXE reads and trades between two saves */
    u32 area_light_modes[24]; /* 0x1ce4: lighting.area_mode */
    u16 shop_ids[14];
    u8 shop_stock[14];
    u16 buttons[12];     /* 0x1d6e: the button masks (pad_state.buttons) */
} StSaveData;

typedef char StSaveDataEventFlagsAt0x144C[offsetof(StSaveData, event_flags) == 0x144c ? 1 : -1];
typedef char StSaveDataSeenBitsAt0x14B4[offsetof(StSaveData, creature_seen_bits) == 0x14b4 ? 1 : -1];
typedef char StSaveDataGroundItemCountsAt0x14C8[offsetof(StSaveData, ground_item_counts) == 0x14c8 ? 1 : -1];
typedef char StSaveDataItemsFoundAt0x1802[offsetof(StSaveData, items_found) == 0x1802 ? 1 : -1];
typedef char StSaveDataVersusAt0x18BC[offsetof(StSaveData, versus) == 0x18bc ? 1 : -1];
typedef char StSaveDataDurabilityAt0x1BA8[offsetof(StSaveData, versus.item_durability) == 0x1ba8 ? 1 : -1];
typedef char StSaveDataLightModesAt0x1CE4[offsetof(StSaveData, area_light_modes) == 0x1ce4 ? 1 : -1];
typedef char StSaveDataSize[sizeof(StSaveData) == 0x1d88 ? 1 : -1];
typedef char StSaveDataPairSize[sizeof(StSaveData[2]) == 0x3b10 ? 1 : -1];

void item_counts_clear(void);
void save_reset_new_game(void);
void area_save_snapshot(int area);
void area_restore_snapshot(int area);
void save_pack_data(StSaveData *save, int fresh);
void save_unpack_data(StSaveData *save);
void area_run_frame_hook(void);

#endif
