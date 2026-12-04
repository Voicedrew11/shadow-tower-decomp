/*
 * VS.EXE interrupt handlers and debug display (src/versus/core/system.c; its pad
 * functions are in versus/core/pad.h).
 */
#ifndef VS_SYSTEM_H
#define VS_SYSTEM_H

#include <kf/lib/types.h>

/* src/versus/core/system.c */
void rcnt2_handler(void);
void debug_pan_display(void);

#endif
