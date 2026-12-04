/*
 * VS.EXE CD functions of its own (src/versus/cd/); the request ring and the
 * routines it shares with ST.EXE are declared in game/cd/cd.h.
 */
#ifndef VS_CD_H
#define VS_CD_H

#include <kf/lib/types.h>
#include <sys/types.h>

/* src/versus/cd/cd_read.c */
int load_file(u_long *buf, char *name, u32 size);
int cd_read_member(int archive_arg, int member_arg, u_long *buf);

/* src/versus/cd/cd_queue.c */
void cd_queue_ready_callback(u_char status, u_char *result);
void cd_queue_sync_callback(u_char status, u_char *result);

#endif
