/*
 * VS.EXE: the versus setup screens (WIP module): the setup page's loop,
 * the team screen (pictures, slots and input), the item request list,
 * the requestable-item test and the memory card screen with the match banking.
 * One translation unit: retail lays out its constants (0x80011110, the
 * request list's picture paths and the card screen's file name prefix)
 * before its one switch table (0x80011160, menu_vs_setup_run's), the order
 * cc1 writes one object's read-only data in.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>

/* Whether each player's memory card holds a usable save, read and set
 * $gp-relative here (main reads them absolutely): these tentative
 * definitions merge into vs.sbss_save_loaded's, which a first-linked
 * object allocates at the end of the first .sbss run. */
u8 save_loaded_1p;
u8 save_loaded_2p;

/* The setup, team and pick screens index both requested items. */
#define VS_PICKED_PAIR

#include <LIBGTE.H>
#include <LIBGPU.H>
#include <versus/core/data.h>
#include <versus/menu/menu.h>
#include <versus/core/main.h>
#include <versus/save/card.h>
#include <versus/core/pad.h>
#include <versus/sound/sound.h>
#include <versus/core/funcs.h>
#include <MALLOC.H>
#include <MEMORY.H>
#include <LIBAPI.H>
#include <psyq/kernel.h>
#include <psyq/libc.h>
#include <versus/core/buffer.h>

/* The module's constants, then its switch table. */
RODATA(0x80011110, 0x6c)

/* The load's RECT initializer: 8 bytes, so .sdata under -G8. */
SDATA(0x8006323c, 0x8)
/* The card path pieces ("bu", "0:", "0:*", "*") and a two-byte SJIS digit:
 * short literals, so .sdata under -G8. */
SDATA(0x80063244, 0x13)

#include "../../versus/menu/setup.c"
#include "../../versus/menu/item_request.c"
#include "../../versus/save/card.c"
