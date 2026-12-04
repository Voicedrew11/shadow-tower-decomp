/*
 * VS.EXE's menu sound effects and their VAB bank. Only the globals and
 * functions the reconstructed code proves are declared.
 */
#ifndef VS_SOUND_H
#define VS_SOUND_H

#include <kf/lib/types.h>
#include <kf/lib/offsetof.h>
#include <sys/types.h>

/* The menu sound bank's VAB id (0x8006335a, bss). */
extern s16 menu_sound_vab_id;

/* The bank's VAB body and header buffers (bss). */
extern u_char menu_vab_body[];
extern u_char menu_vab_head[];

/* A sound bank record: its VAB header, VAB id and body transfer result. */
typedef struct {
    u_char head[4096];   /* 0x0000: the VAB header */
    s16 vab;             /* 0x1000: SsVabOpenHeadSticky's id, -1 on failure */
    s16 trans_result;    /* 0x1002: SsVabTransBodyPartly's result */
} VsSoundBank;

KF_LAYOUT(VsSoundBankSize, sizeof(VsSoundBank) == 0x1004);

/* The two sound banks (0x801604b0, bss). */
extern VsSoundBank sound_banks[2];

/* libsnd's SEQ attribute table (0x801175a8, bss) and SpuGetAllKeysStatus's
 * 24 voice states (0x80117580, bss). */
extern char seq_attr_table[];
extern char voice_status[24];

/* src/versus/sound/menu_sound.c */
void load_menu_sound_bank(void);

/* src/versus/sound/sound.c */
void fighters_play_anim_sounds(void);
short sound_play_tone(u_char tone, int note, int bank);

/* src/versus/sound/xa.c */
void cd_audio_set_volume(short volume);
void xa_cue_bgm(int channel);
void sound_bank_open(int bank);

#endif
