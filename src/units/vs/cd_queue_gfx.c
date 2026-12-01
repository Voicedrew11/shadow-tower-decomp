/*
 * VS.EXE: the frame wait, the CD read-request ring callbacks, the request
 * queue and archive member lookup, the frame buffer swap and the VRAM
 * clear (WIP module). VS's copies of ST.EXE functions from
 * game/cd/cd_request.c, cd_wait.c, cd_file.c, game/gfx/display.c and
 * game/ui/; VS keeps a second copy of the ring callbacks in
 * versus/cd/cd_read.c. Fragments in link order.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <LIBCD.H>
#include <game/cd/cd.h>
#include <versus/core/data.h>
#include <versus/core/funcs.h>

/* unk1 of the current request: the step its read is at. */
#define STEP_SEEK 0
#define STEP_READ 1
#define STEP_DONE 2

/* The VRAM clear's RECT initializer: an 8-byte constant, so .sdata under -G8. */
SDATA(0x80063258, 0x8)

#include "../../versus/cd/cd_queue.c"
#include "../../versus/gfx/frame.c"
