/*
 * XA music and sound banks: the CD audio mixing volume, cueing an XA channel
 * of the music file, and opening a sound bank.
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

/* Sets the CD (serial A) mixing volume, both channels. */
ADDRESS(0x800129bc, 0x2c)
void cd_audio_set_volume(short volume)
{
    SsSetSerialVol(SS_SERIAL_A, volume, volume);
}

/* Selects XA channel `channel` of the music file and seeks to it, muted. */
ADDRESS(0x800129e8, 0x88)
void xa_cue_bgm(int channel)
{
    CdlFILTER filter;
    CdlFILE file;

    while (!CdSearchFile(&file, "\\ST\\VS\\VS_BGM.XA;1"))
        ;
    filter.file = 1;
    filter.chan = channel;
    cd_audio_set_volume(0);
    while (!CdControl(CdlSetfilter, (u_char *)&filter, 0))
        ;
    while (!CdControl(CdlSetloc, (u_char *)&file.pos, 0))
        ;
}

/* Opens sound bank `bank`'s VAB header and transfers its body to SPU
 * memory at 0x3e400 + bank * 0xa000. */
ADDRESS(0x80012a70, 0xe0)
void sound_bank_open(int bank)
{
    VsSoundBank *b = &sound_banks[bank];

    b->vab = SsVabOpenHeadSticky(b->head, -1, bank * 0xa000 + 0x3e400);
    if (b->vab != -1) {
        b->trans_result = SsVabTransBodyPartly(shared_buffer.bank[bank], 0x12c00, b->vab);
        if (b->trans_result == b->vab)
            SsVabTransCompleted(SS_WAIT_COMPLETED);
    }
}
