/*
 * VS.EXE's setup screens' pad shorthands, private to object vs.menu
 * (src/units/vs/menu.c): src/versus/menu/setup.c and item_request.c.
 */
#ifndef VS_MENU_LOCAL_H
#define VS_MENU_LOCAL_H

#define PAD(n) (vs_pad_state.pads[(n)])
#define PRESSED (PAD(0).pressed | PAD(1).pressed)
#define REPEAT (PAD(0).pressed_repeat | PAD(1).pressed_repeat)

#endif
