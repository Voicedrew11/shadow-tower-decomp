/* VS.EXE object vs.menu_vs_setup_draw (WIP module boundary): versus/menu/setup_draw.c. */
#include <kf/lib/address.h>

/* menu_vs_setup_draw_notice's box widths. */
RODATA(0x80011290, 0x18)
/* The red and light text colours: 4-byte initializers, so .sdata under
 * -G8 (the light one is merged across the three dialogs). */
SDATA(0x800632c8, 0x8)

#include "../../versus/menu/setup_draw.c"
