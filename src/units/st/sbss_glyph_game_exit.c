/*
 * ST.EXE: a data-only module (WIP) defining the 0x800881a0-0x800881a7 part of the
 * first .sbss run. It links before the code (link = "first"): the -G8
 * modules that use these words (st.render, st.menu,
 * st.menu_equip_arrange, ...) read most of them with lui pairs, so none
 * of them allocated the run, while st.loop, the second object, reads
 * game_exit_request inside it $gp-relative.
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
#include <game/core/data.h>
#include <game/menu/menu.h>
#include <game/ui/text.h>

DATA(0x800881a0, 0x2, ".sbss")
u16 text_scroll_list;
DATA(0x800881a2, 0x2, ".sbss")
u16 DAT_800881a2;
DATA(0x800881a4, 0x4, ".sbss")
s32 game_exit_request;
