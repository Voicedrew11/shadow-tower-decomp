#ifndef ST_AREA_HOOKS_H
#define ST_AREA_HOOKS_H

/* The current area's handlers (area_state.hooks): 32 slots, the handler
 * table an overlay starts with after its id (FdatHeader.hooks, maps/fdat_header.h);
 * called without arguments unless noted. area_state.hooks is set only by
 * the area loader area_load_update: to area_hooks_default (every slot
 * area_hook_none) while an area loads, then to the loaded overlay's table
 * (overlay_area_hooks). The value sources of each called slot are listed in
 * config/retail/indirect_pointers.tsv. */
typedef struct {
    void (*examine)();   /* 0x00: the examine action, (position, facing) (player_examine) */
    void (*frame)(void); /* 0x04: per frame (area_run_frame_hook) */
    void (*unk08)();
    void (*unk0C)();
    void (*unk10)();
    void (*loaded)(void); /* 0x14: called once the area is loaded (area_load_update) */
    void (*item_added)(); /* 0x18: item id rose by one, (id) (item_add) */
    void (*unk1C)();
    void (*load_object)(); /* 0x20: a table B entry kind objects_load does not know, (entry, record) */
    void (*update_object)(void); /* 0x24: a table B entry kind objects_update does not handle */
    void (*unk28)();
    void (*unk2C)();
    void (*item_used)(); /* 0x30: item use (item id, or 0x4000 | the table B index when key
                          * item 0x114 unlocks that object) (item_use) */
    void (*player_died)(void); /* 0x34: the player died (player_update) */
    void (*unk38)();
    void (*unk3C)();
    void (*creature_pick_move)(void); /* 0x40: per table A entry, every fourth frame (creatures_update) */
    void (*creature_step_script)(void); /* 0x44: per table A entry, every frame */
    void (*unk48[14])();
} AreaHooks;

typedef char AreaHooksSize[sizeof(AreaHooks) == 0x80 ? 1 : -1];

#endif
