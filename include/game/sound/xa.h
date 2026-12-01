/*
 * ST.EXE XA voice playback for table A entries and still images
 * (src/game/sound/xa.c). Field names stay address-derived.
 */
#ifndef ST_XA_H
#define ST_XA_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <game/world/vis.h>

/*
 * The XA stream lengths in units of two sectors (xa_stream_finished
 * compares the sectors played with twice the length) per stream file
 * (game_progress.xa_positions) and channel:
 * 48 rows of 6 words, the file count of the save block's per-file arrays
 * (load data, owner unknown).
 */
extern u32 xa_stream_lengths[48][6];

void xa_ready_callback(u8 intr, u8 *result);
/* The channel travels as a word; playback uses its low byte. */
void xa_start_stream(u8 file, int channel);
int xa_stream_finished(void);
void xa_stop_stream(void);
void talk_load_image(int id, int full);
void creature_talk(Creature *e, int fixed, int arg2);
void talk_show_message(int id);

#endif
