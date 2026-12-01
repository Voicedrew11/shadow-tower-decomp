/*
 * The effect spawner's and update's macros, private to objects
 * st.effect_spawn (src/game/effect/effect_spawn.c, effect_update.c) and
 * vs.effect_spawn_run (src/versus/effect/effect_spawn.c, effect_update.c).
 */
#ifndef ST_EFFECT_LOCAL_H
#define ST_EFFECT_LOCAL_H

/* The same scale on the three axes. */
#define SCALE(e, s) (e)->scale.vx = (e)->scale.vy = (e)->scale.vz = (s)

/* The attack's reach, and the same as its height. */
#define REACH(e, r)                                                            \
    (e)->reach = (r);                                                           \
    (e)->attack_height = (r) | 0x80000000

#endif
