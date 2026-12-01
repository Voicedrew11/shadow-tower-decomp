/*
 * ST.EXE's pause menu macro, private to object st.menu (src/units/st/menu.c):
 * src/game/menu/equip_info.c, creature_book.c, arrange_icons.c and
 * use_item.c.
 */
#ifndef ST_MENU_LOCAL_H
#define ST_MENU_LOCAL_H

/* The CD file buffer (cd_file_buffer) follows cd_state; these screens spell
 * it from cd_state's base, which GCC then shares with cd_state.load_cursor. */
#define CD_BUFFER ((u_long *)(&cd_state + 1))

#endif
