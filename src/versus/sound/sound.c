/*
 * Sound effects: libsnd start-up, playing a tone, and the fighters' animation-
 * keyed sounds.
 * Part of VS.EXE object vs.main (src/units/vs/main.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <psyq/libc.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <LIBCD.H>
#include <LIBSPU.H>
#include <LIBSND.H>
#include <LIBSN.H>
#include <game/model/mesh.h>
#include <game/anim/anim.h>
#include <versus/core/data.h>
#include <versus/core/buffer.h>
#include <versus/core/pad.h>
#include <versus/core/scratch.h>
#include <versus/sound/sound.h>
#include <versus/core/funcs.h>
#include <INLINE_C.H>
#include <versus/menu/menu.h>
#include <versus/core/main.h>
#include <psyq/kernel.h>
#include <LIBPAD.H>
#include <LIBMCRD.H>
#include <game/core/data.h>

/* Starts libsnd: the SEQ attribute table, 60 Hz ticks, studio reverb at
 * depth 40, CD audio mixed in, full master volume. */
ADDRESS(0x80013aec, 0x88)
void sound_init(void)
{
    SsInit();
    SsSetMVol(0, 0);
    SsSetTableSize(seq_attr_table, 2, 1);
    SsSetTickMode(SS_TICK60);
    SsStart2();
    SsUtSetReverbType(SS_REV_TYPE_STUDIO_C);
    SsUtReverbOn();
    SsUtSetReverbDepth(40, 40);
    SsSetSerialAttr(SS_SERIAL_A, SS_MIX, SS_SON);
    SsSetMVol(127, 127);
}

/* Keys on `tone` of sound bank `bank` at `note` (clamped to 0-127) when a
 * voice is free; returns the voice SsUtKeyOn picked, or -1. The scan reads
 * the states one entry low (status[22] down to status[-1]), as retail does. */
ADDRESS(0x80013b74, 0xe8)
short sound_play_tone(u_char tone, int note, int bank)
{
    int i;

    if (note < 0)
        note = 0;
    else if (note >= 128)
        note = 127;
    SpuGetAllKeysStatus(voice_status);
    for (i = 23; i != -1; i--) {
        if (voice_status[i - 1] == SPU_OFF)
            return SsUtKeyOn(sound_banks[bank].vab, 0, tone, note, 0, 32, 32);
    }
    return -1;
}

/* Keys the entry's tone on for fighter i, at a random note from 58 to 62.
 * Every trigger test ends in its own copy of this call. */
#define KEY_ON_TONE() sound_play_tone(tone, (rand() * 5 >> 15) + 58, i)

/*
 * Plays both fighters' animation sound effects. The fighter's state (and
 * in states 2 and 6 its key frame) picks a sound entry, which keeps the
 * last pick for other states; its trigger fires when the animation frame
 * passes the entry's frame (kind 1, or kind 2 on 11 frame bits; kind 8
 * then at random), or every `period` / 20 frames (kind 4). The tone is
 * keyed on at a random note from 58 to 62.
 */
ADDRESS(0x80013c5c, 0x414)
void fighters_play_anim_sounds(void)
{
    int i;
    int entry;
    VsFighter *f;
    VsFighterData *d;
    u16 trigger;
    u16 tone;
    int operand;
    int kind;

    for (i = 0; i < 2; i++) {
        f = &shared_buffer.fighter[i];
        d = &f->data;
        switch (f->state) {
        case FIGHTER_STATE_STAND:
        case FIGHTER_STATE_GUARD:
            entry = FIGHTER_ANIM_STAND;
            break;
        case FIGHTER_STATE_WALK:
            entry = FIGHTER_ANIM_WALK;
            break;
        case FIGHTER_STATE_COMBO:
            if (f->anim == d->anims[FIGHTER_ANIM_COMBO].anim)
                entry = FIGHTER_ANIM_COMBO;
            else if (f->anim == d->anims[FIGHTER_ANIM_COMBO_CIRCLE].anim)
                entry = FIGHTER_ANIM_COMBO_CIRCLE;
            else if (f->anim == d->anims[FIGHTER_ANIM_COMBO_CROSS].anim)
                entry = FIGHTER_ANIM_COMBO_CROSS;
            break;
        case FIGHTER_STATE_GAUGE_ATTACK:
            if (f->anim == d->anims[FIGHTER_ANIM_GAUGE_ATTACK].anim)
                entry = FIGHTER_ANIM_GAUGE_ATTACK;
            else if (f->anim == d->anims[FIGHTER_ANIM_GAUGE_CIRCLE].anim)
                entry = FIGHTER_ANIM_GAUGE_CIRCLE;
            else if (f->anim == d->anims[FIGHTER_ANIM_GAUGE_CROSS].anim)
                entry = FIGHTER_ANIM_GAUGE_CROSS;
            break;
        case FIGHTER_STATE_HURT:
            entry = FIGHTER_ANIM_HURT;
            break;
        case FIGHTER_STATE_DOWN:
            entry = FIGHTER_ANIM_DOWN;
            break;
        }
        trigger = d->sounds[entry].trigger;
        tone = d->sounds[entry].tone;
        kind = trigger & 0xf000;
        operand = trigger & 0xfff;
        switch (kind) {
        case 0x1000:
            if (f->anim_step > 0) {
                int frame = f->anim_frame;
                u16 at = operand;

                if (at >= frame - f->anim_step * frames_per_draw && at < frame)
                    KEY_ON_TONE();
            } else {
                int frame = f->anim_frame;
                u16 at = operand;

                if (frame - f->anim_step * frames_per_draw >= at && frame < at)
                    KEY_ON_TONE();
            }
            break;
        case 0x2000:
            if (f->anim_step > 0) {
                int at = trigger & 0x7ff;
                int frame = f->anim_frame & 0x7ff;

                if (at >= frame - f->anim_step * frames_per_draw && at < frame)
                    KEY_ON_TONE();
            } else {
                int at = trigger & 0x7ff;
                int frame = f->anim_frame & 0x7ff;

                if (frame - f->anim_step * frames_per_draw >= at && frame < at)
                    KEY_ON_TONE();
            }
            break;
        case 0x8000:
            if (f->anim_step > 0) {
                int frame = f->anim_frame;
                u16 at = operand;

                if (at >= frame - f->anim_step * frames_per_draw && at < frame && (rand() >> 3) < at)
                    KEY_ON_TONE();
            } else {
                int frame = f->anim_frame;
                u16 at = operand;

                if (frame - f->anim_step * frames_per_draw >= at && frame < at && (rand() >> 3) < at)
                    KEY_ON_TONE();
            }
            break;
        case 0x4000: {
            u16 at = operand;

            if (at != 0 && vs_pad_state.rate_vsync / 20 % at == 0)
                KEY_ON_TONE();
            break;
        }
        }
    }
}
