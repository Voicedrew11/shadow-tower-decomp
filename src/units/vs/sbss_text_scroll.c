/*
 * VS.EXE: a data-only module (WIP) defining the 0x80063340-0x8006334f block of the
 * first .sbss run. It links before the code (link = "first"): the start-up
 * module reads part of the run with lui pairs, so it cannot have allocated
 * it, and an earlier object did (docs/executable-linking.md).
 * PSYLINK allocates each object's small COMMON after the previous
 * object's, starting eight-aligned, in symbol-hash bucket order
 * (docs/executable-linking.md); the run splits at eight-byte boundaries
 * into blocks whose spellings ascend in bucket, one object each.
 * A code unit that reads a word $gp-relative keeps a tentative
 * definition, which merges here.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <versus/core/data.h>
#include <versus/core/main.h>
#include <versus/save/card.h>
#include <versus/sound/sound.h>

DATA(0x80063340, 0x2, ".sbss")
u16 text_scroll;
/* Unreferenced; the layout is the same without it, so it may be alignment padding. */
DATA(0x80063342, 0x2, ".sbss")
u16 DAT_80063342;
/* Unreferenced; the layout is the same without it, so it may be alignment padding. */
DATA(0x80063344, 0x4, ".sbss")
s32 DAT_80063344;
/* Unreferenced (layout evidence only). */
DATA(0x80063348, 0x8, ".sbss")
u8 DAT_80063348[8];
