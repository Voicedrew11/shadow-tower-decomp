/*
 * VS.EXE: the empty function VS's effect_emit_current calls where ST.EXE's
 * calls effect_emit, and an effect flag test (WIP module); VS emits no
 * effect sub-effects.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/effect/effect.h>
#include <versus/effect/effect.h>

ADDRESS(0x80032200, 0x8)
void effect_emit(u_long flags, int kind, StEffectDef *def, int arg, VECTOR *pos)
{
    (void)flags;
    (void)kind;
    (void)def;
    (void)arg;
    (void)pos;
}

/* 0 for an effect whose flag 0x40 is set (in ST.EXE the flag of the
 * viewer's effects, which home on creatures), else 5; nothing in VS.EXE
 * calls it. */
ADDRESS(0x80032208, 0x20)
int effect_level_by_flag(StEffect *e)
{
    int kind = e->flags & 0x40;

    if (kind)
        kind = 0;
    else
        kind = 5;
    return kind;
}
