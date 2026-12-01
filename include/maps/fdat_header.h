/*
 * The header every FDAT.T map overlay starts with: its id, the area handler
 * table ST.EXE calls through and the word after it (maps/fdat.h declares the
 * rest of what the overlays share).
 */
#ifndef ST_FDAT_HEADER_H
#define ST_FDAT_HEADER_H

#include <kf/lib/types.h>
#include <kf/lib/offsetof.h>
#include <game/area/hooks.h>

/* The table at the overlay's first byte (WIP layout). */
typedef struct {
    s32 id;              /* 0x00: the overlay's id (0x37 in FDAT_002.BIN) */
    AreaHooks hooks;     /* 0x04: the area's handlers (area_state.hooks points here) */
    s32 unk84;           /* 0x84: id + 0x33 in every overlay */
} FdatHeader;

typedef char FdatHeaderHooksAt4[offsetof(FdatHeader, hooks) == 4 ? 1 : -1];
typedef char FdatHeaderUnk84At0x84[offsetof(FdatHeader, unk84) == 0x84 ? 1 : -1];

#endif
