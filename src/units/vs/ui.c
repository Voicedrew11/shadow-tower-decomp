/*
 * VS.EXE: the menu text and window drawing (WIP module, from ui_draw_glyph
 * through card_draw_file_list, which reads the text clip statics): the text and
 * number printers, rectangles, frames, arrows and tiles, the card file
 * list. ST.EXE links copies of most of these routines.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <versus/core/data.h>
#include <versus/menu/menu.h>
#include <versus/save/card.h>

/* card_draw_file_list's fighter picture table (the module's constant pool) and
 * its two RECT initializers (8 bytes each, so .sdata under -G8). */
RODATA(0x8001117c, 0xc0)
SDATA(0x80063260, 0x10)

#include "../../versus/ui/text.c"
#include "../../versus/ui/ui_draw.c"
#include "../../versus/save/card_list_draw.c"
