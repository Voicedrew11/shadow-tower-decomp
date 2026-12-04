/*
 * ST.EXE sound functions (src/game/sound/sound.c, WIP module): the sound system's
 * start and stop, the one-shot and positional sound players, the listener,
 * and the VAB bank loads through the CD request ring. The sound state block
 * itself is game/core/data.h's SoundState.
 */
#ifndef ST_SOUND_H
#define ST_SOUND_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/core/data.h>
#include <game/cd/cd.h>

/* src/game/sound/sound.c */
void play_landing_sound(int damage);
void play_footstep_sound(int volume);
void func_80057c30(void);
void play_warp_sound(void);
void play_warp_sound_high(void);
void play_double_damage_sound(void);
void play_confirm_sound(void);
void play_cancel_sound(void);
void play_cursor_sound(void);
void play_refuse_sound(void);
void play_unlock_sound(void);
void play_locked_sound(void);
s16 sound_play_positional(int id, VECTOR *pos, int volume, int range, int fade, int note);
/* The voice started (the overlays keep it in Creature.voice; see sound.c). */
int sound_play_at(int id, VECTOR *pos, short volume, int note);
int sound_play_at_range(int id, VECTOR *pos, short volume, int range, int fade, int note);
s16 sound_key_on(int id, int left, int right, int note);
void sound_key_off(short voice, int id, int note);
StSoundBuf *sound_bank_find_buffer(int first, int count, int buf, int bufs, int *index);
void sound_bank_read_done(StCdRequest *request);

/* src/game/sound/sound.c */
void play_death_sound(void);
void sound_init(void);
void sound_shutdown(void);
void sound_set_listener(VECTOR *a, SVECTOR *b);
s16 sound_play(int sound, int volume);

/* src/game/sound/sound_bank.c */
void sound_stop(s16 voice, int sound);
void sound_bank_transfer_body(void);
void sound_bank_load(int archive, int index, int slot);

#endif
