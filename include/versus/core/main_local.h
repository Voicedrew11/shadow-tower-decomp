/*
 * VS.EXE's start-up module macros, private to object vs.main: src/versus/core/main.c and src/versus/gfx/tim.c.
 */
#ifndef VS_MAIN_LOCAL_H
#define VS_MAIN_LOCAL_H

/* The packet buffers' size in words. */
#define PACKET_WORDS (0x20000 / 4)

/* The file's mesh model. */
#define ANIM_MODEL(file) ((u8 *)(file) + (file)->model)

#endif
