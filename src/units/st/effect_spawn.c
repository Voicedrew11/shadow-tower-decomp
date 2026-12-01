/*
 * ST.EXE: the effect spawner, mover and per-kind update as one
 * translation unit (WIP module, -G8: the update's three small initialisers
 * are .sdata), 0x80036484..0x8003bc10. effect_spawn's switch tables start at
 * 0x800114cc, 4 mod 8 relative to the world renderer's read-only data, so
 * they open a new object; effect_update's switch tables at 0x800118a4
 * are 8-aligned relative to that start: one object's read-only data.
 * Fragments in link order: the spawner, the movement helpers, the VRAM
 * moves ST.EXE and VS.EXE share, the per-kind update. SCALE and REACH are
 * used by both the spawner and the update, so they stay here.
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

RODATA(0x800114cc, 0x7b0)
/* The script's flame frames, smoke strip VRAM source and spark frames. */
SDATA(0x80088018, 0x14)

/* The same scale on the three axes. */
#define SCALE(e, s) (e)->scale.vx = (e)->scale.vy = (e)->scale.vz = (s)

/* The attack's reach, and the same as its height. */
#define REACH(e, r)                                                            \
    (e)->reach = (r);                                                           \
    (e)->attack_height = (r) | 0x80000000

#include "../../game/effect/effect_spawn.c"
#include "../../game/effect/effect_move.c"
#include "../../game/gfx/vram.c"
#include "../../game/effect/effect_update.c"
