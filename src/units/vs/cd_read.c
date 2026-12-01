/*
 * VS.EXE: the loading-display frame step, word/halfword copies, the
 * malloc wrappers, the CD read-request ring callbacks, BCD/CD position
 * helpers, the plain CD reader and a whole-file reader (WIP module).
 * VS's copies of ST.EXE functions from game/ui/loading_screen.c,
 * game/core/memory.c and heap.c, game/cd/cd_request.c, cd_wait.c and
 * cd_file.c; VS keeps a 4-entry request ring. Fragments in link order.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <MALLOC.H>
#include <LIBETC.H>
#include <LIBCD.H>
#include <game/cd/cd.h>
#include <versus/core/data.h>
#include <versus/core/funcs.h>

/* unk1 of the current request: the step its read is at. */
#define STEP_SEEK 0
#define STEP_READ 1
#define STEP_DONE 2

#include "../../versus/core/memory.c"
#include "../../versus/cd/cd_read.c"
