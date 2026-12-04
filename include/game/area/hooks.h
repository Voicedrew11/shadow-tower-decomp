#ifndef ST_AREA_HOOKS_H
#define ST_AREA_HOOKS_H

#include <kf/lib/offsetof.h>

/* One handler slot. The slots have their own signatures (noted per slot
 * below; most take nothing), and one empty handler (area_hook_none,
 * map_hook_none) fills slots of every signature, so the table stores each
 * handler as this code pointer and a call casts it to the slot's
 * signature. */
typedef void (*AreaHook)(void);

/* The current area's handlers (area_state.hooks): 32 slots, the handler
 * table an overlay starts with after its id (FdatHeader.hooks, maps/fdat_header.h);
 * called without arguments unless noted. area_state.hooks is set only by
 * the area loader area_load_update: to area_hooks_default (every slot
 * area_hook_none) while an area loads, then to the loaded overlay's table
 * (overlay_area_hooks). The value sources of each called slot are listed in
 * config/retail/indirect_pointers.tsv. */
typedef struct {
    AreaHook examine; /* 0x00: the examine action, (position, facing) (player_examine) */
    AreaHook frame; /* 0x04: per frame (area_run_frame_hook) */
    AreaHook unk08;
    AreaHook unk0C;
    AreaHook unk10;
    AreaHook loaded; /* 0x14: called once the area is loaded (area_load_update) */
    AreaHook item_added; /* 0x18: item id rose by one, (id) (item_add) */
    AreaHook unk1C;
    AreaHook
            load_object; /* 0x20: a table B entry kind objects_load does not know, (entry, record) */
    AreaHook update_object; /* 0x24: a table B entry kind objects_update does not handle */
    AreaHook unk28;
    AreaHook unk2C;
    AreaHook item_used; /* 0x30: item use (item id, or 0x4000 | the table B index when key
                          * item 0x114 unlocks that object) (item_use) */
    AreaHook player_died; /* 0x34: the player died (player_update) */
    AreaHook unk38;
    AreaHook unk3C;
    AreaHook
            creature_pick_move; /* 0x40: per table A entry, every fourth frame (creatures_update) */
    AreaHook creature_step_script; /* 0x44: per table A entry, every frame */
    AreaHook unk48[14];
} AreaHooks;

KF_RETAIL_LAYOUT(AreaHooksSize, sizeof(AreaHooks) == 0x80);
#endif
