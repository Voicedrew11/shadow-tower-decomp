/*
 * Moving the current effect: the attack move and the two step-backs. VS's
 * copies of ST.EXE's game/effect/effect_move.c functions; the VRAM pair that
 * follows in this object is the shared game/gfx/vram.c.
 * Part of VS.EXE object vs.effect_spawn_run (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <sys/types.h>
#include <game/effect/effect.h>
#include <versus/effect/effect.h>
#include <versus/core/funcs.h>

/* The effect attack, then moves the current effect and turns its roll by
 * `spin`; returns the attack's result. */
ADDRESS(0x8003333c, 0x78)
int effect_attack_move(int arg0, u_long height, int spin)
{
    StEffect *e = vs_effects.cur;
    int result = effect_reaches_opponent(arg0, height);

    e->position.vx += e->velocity.vx;
    e->position.vy += e->velocity.vy;
    e->position.vz += e->velocity.vz;
    e->rotation.vz = (e->rotation.vz - spin) & 0xfff;
    return result;
}

/* Moves the current effect back by its velocity. */
ADDRESS(0x800333b4, 0x40)
void effect_step_back(void)
{
    StEffect *e = vs_effects.cur;

    e->position.vx -= e->velocity.vx;
    e->position.vy -= e->velocity.vy;
    e->position.vz -= e->velocity.vz;
}

/* Moves the current effect back by half its velocity. */
ADDRESS(0x800333f4, 0x7c)
void effect_step_back_half(void)
{
    StEffect *e = vs_effects.cur;

    e->position.vx -= e->velocity.vx / 2;
    e->position.vy -= e->velocity.vy / 2;
    e->position.vz -= e->velocity.vz / 2;
}
