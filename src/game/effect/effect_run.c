/*
 * ST.EXE: clearing and running the effect pool (WIP module, after the
 * effect spawner, mover and per-kind update unit src/units/st/effect_spawn.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <game/core/funcs.h>
#include <game/effect/effect.h>

ADDRESS(0x8003bc10, 0x30)
void effects_clear(void)
{
    StEffect *e = effects.slots;
    u16 i;

    for (i = 0; i < ST_EFFECT_SLOTS; i++) {
        e->flags = ST_EFFECT_FREE;
        e++;
    }
}

/* Runs every live effect for one frame through the interpreter, freeing
 * those whose time is up. */
ADDRESS(0x8003bc40, 0xd4)
void effects_run(void)
{
    StEffect *e = effects.slots;

    for (effects.index = 0; effects.index < ST_EFFECT_SLOTS; effects.index++) {
        if (e->flags != ST_EFFECT_FREE) {
            effects.cur = e;
            effects.def = &effects.defs[e->kind];
            if (--e->life == -1)
                e->flags = ST_EFFECT_FREE;
            else
                effect_update();
        }
        e++;
    }
}
