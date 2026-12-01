/*
 * Effect movement helpers for the per-kind update: accelerate, home in on a
 * target, fire a projectile request, attack while moving and step back.
 * Part of ST.EXE object st.effect_spawn (src/units/st/effect_spawn.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/core/data.h>
#include <game/world/vis.h>
#include <game/core/funcs.h>
#include <game/player/player.h>
#include <game/effect/effect.h>
#include <LIBGPU.H>
#include <game/anim/anim.h>

/*
 * Adds `accel` (scaled by vector_scale) to the current effect's velocity,
 * limits its length to `limit` and moves the effect by it; then, unless
 * `height` is -1, requests an attack (effect_attack). Returns -1 when the
 * attack was made, else 0.
 */
ADDRESS(0x80037e10, 0x1e8)
int effect_accelerate(int scale, int limit, int attack, int height, SVECTOR *accel)
{
    StEffect *e = effects.cur;
    int length;

    vector_scale(scale, accel);
    e->velocity.vx += accel->vx;
    e->velocity.vy += accel->vy;
    e->velocity.vz += accel->vz;
    length = vector_length_xyz(e->velocity.vx, e->velocity.vy, e->velocity.vz);
    if (limit < length) {
        e->velocity.vx = e->velocity.vx * limit / length;
        e->velocity.vy = e->velocity.vy * limit / length;
        e->velocity.vz = e->velocity.vz * limit / length;
    }
    e->position.vx += e->velocity.vx;
    e->position.vy += e->velocity.vy;
    e->position.vz += e->velocity.vz;
    if (height != -1 && effect_attack(attack, height, 0))
        return -1;
    return 0;
}

/*
 * Turns the current effect toward its target (the entry creature_find_in_cone
 * finds for an effect with flag 0x40, else the viewer when player_distance_in_arc
 * allows) by at most `turn`, and accelerates it along its heading; with
 * `scale_near` instead of `scale` while the target is within `near`.
 */
ADDRESS(0x80037ff8, 0x1b0)
int effect_home(int limit, int scale, int turn, int attack, int height, int near,
                int scale_near, int range)
{
    StEffect *e = effects.cur;
    VECTOR target;
    SVECTOR dir;
    SVECTOR v;
    int dist;
    Creature *t;

    if (e->flags & 0x40) {
        t = creature_find_in_cone(&e->position, e->rotation.vy, e->rotation.vx, 24000, range, range, &dist, 0);
        if (t == NULL)
            goto move;
        target.vx = t->position.vx;
        target.vy = t->position.vy - (t->height >> 1);
        target.vz = t->position.vz;
    aim:
        vector_to_angles(target.vx - e->position.vx, target.vy - e->position.vy,
                      target.vz - e->position.vz, &dir);
        e->rotation.vx = angle_step_toward(e->rotation.vx, dir.vx, turn);
        e->rotation.vy = angle_step_toward(e->rotation.vy, dir.vy, turn);
    } else {
        dist = player_distance_in_arc(&e->position, e->rotation.vy, 24000, 4096);
        if (dist == -1)
            goto move;
        target.vx = viewer.position.vx;
        target.vy = viewer.position.vy;
        target.vz = viewer.position.vz;
        goto aim;
    }
move:
    vector_from_angles(&e->rotation, &v);
    if (dist >= 0 && near >= dist)
        scale = scale_near;
    return effect_accelerate(scale, limit, attack, height, &v);
}

/*
 * Fires a kind-128 projectile request (player_distance_in_reach) from the current
 * effect along its velocity once its countdown has run out, then moves
 * it and turns its roll by `spin`. Returns 128 when the request was
 * taken, else 0.
 */
ADDRESS(0x800381a8, 0x158)
int effect_fire(int arg0, int height, int spin)
{
    StEffect *e = effects.cur;
    CollisionState *req;
    int fired = 0;

    if (e->attack_delay == 0) {
        req = &vis_lists;
        req->position = e->position;
        req->radius = arg0;
        req->height = height;
        req->velocity = e->velocity;
        req->speed = SquareRoot0(e->velocity.vx * e->velocity.vx + e->velocity.vz * e->velocity.vz);
        req->heading = ratan2(e->velocity.vz, e->velocity.vx);
        vis_lists.tests = 128;
        fired = (player_distance_in_reach(req) != -1) << 7;
        e->position.vx += e->velocity.vx;
        e->position.vy += e->velocity.vy;
        e->position.vz += e->velocity.vz;
        e->rotation.vz = (e->rotation.vz - spin) & 0xfff;
    } else {
        e->attack_delay--;
    }
    return fired;
}

/* effect_attack, then moves the current effect and turns its roll by
 * `spin`; returns the attack's result. */
ADDRESS(0x80038300, 0x7c)
int effect_attack_move(int arg0, u_long height, int spin)
{
    StEffect *e = effects.cur;
    int result = effect_attack(arg0, height, 0);

    e->position.vx += e->velocity.vx;
    e->position.vy += e->velocity.vy;
    e->position.vz += e->velocity.vz;
    e->rotation.vz = (e->rotation.vz - spin) & 0xfff;
    return result;
}

/* Moves the current effect back by its velocity (no direct callers). */
ADDRESS(0x8003837c, 0x40)
void effect_step_back(void)
{
    StEffect *e = effects.cur;

    e->position.vx -= e->velocity.vx;
    e->position.vy -= e->velocity.vy;
    e->position.vz -= e->velocity.vz;
}

/* Moves the current effect back by half its velocity (no direct
 * callers). */
ADDRESS(0x800383bc, 0x7c)
void effect_step_back_half(void)
{
    StEffect *e = effects.cur;

    e->position.vx -= e->velocity.vx / 2;
    e->position.vy -= e->velocity.vy / 2;
    e->position.vz -= e->velocity.vz / 2;
}
