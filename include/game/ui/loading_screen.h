/*
 * ST.EXE loading screen (src/game/ui/loading_screen.c).
 */
#ifndef ST_LOADING_SCREEN_H
#define ST_LOADING_SCREEN_H

#include <kf/lib/types.h>
#include <sys/types.h>

/* src/game/ui/loading_screen.c */
void loading_screen_find_file(void);
void loading_screen_show(void);
void loading_screen_end(void);
void loading_screen_step(void);

#endif
