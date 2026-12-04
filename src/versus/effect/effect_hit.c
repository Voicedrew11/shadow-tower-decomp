/*
 * VS.EXE: the emptied effect sound and the effect hit test (WIP module), in
 * the place of ST.EXE's effect_play_sound and effect_attack (src/game/effect/effect.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/effect/effect.h>
#include <versus/core/data.h>
#include <versus/effect/effect.h>
#include <versus/core/buffer.h>

/* Empty in VS (no effect plays a sound; nothing calls it): ST.EXE's
 * effect_play_sound slot, as effect_emit is ST's effect_emit slot. */
ADDRESS(0x80032108, 0x8)
void effect_play_sound(StEffect *e, int id) {
    (void)e;
    (void)id;
}

/*
 * Whether the current effect reaches the opponent of its owner: the
 * horizontal distance from the opponent within `reach` plus its hit
 * radius, unless the opponent is in state 3 or 4. ST.EXE's effect_attack
 * requests the hit instead.
 */
ADDRESS(0x80032110, 0xf0)
int effect_reaches_opponent(int reach, u_long height) {
    StEffect *e = vs_effects.cur;
    VsFighter *f = &shared_buffer.fighter[1 - e->owner.vs.fighter];
    SVECTOR d;
    int r;

    (void)height;
    if ((u16)(f->state - 3) < 2) {
        return 0;
    }

    d.vx = f->position.vx - e->position.vx;
    d.vz = f->position.vz - e->position.vz;
    r = reach + f->data.radius;

    return d.vx * d.vx + d.vz * d.vz <= r * r;
}
