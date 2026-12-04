/*
 * ST.EXE creature talk: the talk picture, the XA voice stream and the
 * message box (src/game/ui/talk.c).
 */
#ifndef ST_TALK_H
#define ST_TALK_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <game/world/vis.h>

/* src/game/ui/talk.c */
int xa_stream_finished(void);
void xa_stop_stream(void);
void talk_load_image(int id, int full);
void creature_talk(Creature *e, int fixed, int arg2);
void talk_show_message(int id);

#endif
