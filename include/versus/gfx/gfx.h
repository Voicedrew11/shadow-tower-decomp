/*
 * VS.EXE display, TIM upload and asynchronous texture loads of its own
 * (src/versus/gfx/); the frame routines it shares with ST.EXE are declared in
 * game/gfx/gfx.h.
 */
#ifndef VS_GFX_H
#define VS_GFX_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>

/* src/versus/gfx/tim.c */
void tim_load_images_shifted(u_long *data, int page, int clut_y);
void tim_load_images_at(u_long *data, DVECTOR *pos, DVECTOR *clut_pos);
void fighter_offset_textures(int id);
void fighter_set_semi_trans(int id, int mode);

/* src/versus/gfx/tim_async.c */
void tim_load_async_nop(void);
int cd_queue_busy(void);
void tim_load_member_done(void);
void tim_load_member_async(int archive_arg, int member_arg, s32 x, s32 y);

/* src/versus/gfx/display.c */
void pc_read_file(char *name, void *buf, int size);

#endif
