/*
 * VS.EXE round HUD and UI drawing of its own (src/versus/ui/); the text and
 * rectangle helpers it shares with ST.EXE are declared in game/ui/text.h.
 */
#ifndef VS_UI_H
#define VS_UI_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>

/* src/versus/ui/round_hud.c */
void round_draw_backdrop(int hold);
void hud_draw_clock(int time);
void hud_draw_gauges(int level);
void hud_draw_round_wins(int phase, int scale);
void hud_draw_clock_value(int value, int level);
void hud_draw_banner(int kind, int level);
void hud_draw_round_banner(int kind, int level, int size);
void hud_draw_dialog_box(int level, int wide);
void hud_draw_fighter_names(int level);
int round_draw_opening(int frame);
void model_draw_part_at(u8 *model, int part, SVECTOR *pos, SVECTOR *rot, SVECTOR *scale);

/* src/versus/ui/ui_draw.c */
void menu_draw_background_lowres(void);

/*
 * src/versus/ui/cell_grid.c. Retail compiled vs.menu_creature_book_entry
 * without this prototype in scope: its call sees a function returning a word
 * (nothing reads the result, but reload then keeps the inches quotient's high
 * word out of $v0, `mfhi v1`). That unit defines VS_UI_DRAW_CELL_GRID_OLD_STYLE
 * (config/units.toml) and sees that view.
 */
#ifndef VS_UI_DRAW_CELL_GRID_OLD_STYLE
void ui_draw_cell_grid(DVECTOR *pos, DVECTOR *tex, DVECTOR *clut, CVECTOR *color, int arg4);
#else
int ui_draw_cell_grid(DVECTOR *pos, DVECTOR *tex, DVECTOR *clut, CVECTOR *color, int arg4);
#endif

#endif
