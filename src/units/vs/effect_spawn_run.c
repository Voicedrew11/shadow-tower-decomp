/*
 * The effects: spawning an effect, moving it, the
 * VRAM block move and roll, the per-kind effect update, the effect
 * pool and the effects' model draw. One translation unit: retail lays out
 * its constants (0x800118c4, the model draw's initializers) before its
 * switch tables (0x80011934, effect_spawn's and effect_update's), the
 * order cc1 writes one object's read-only data in.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/effect/effect.h>
#include <versus/core/data.h>
#include <versus/core/buffer.h>
#include <versus/effect/effect.h>
#include <LIBGPU.H>
#include <versus/core/funcs.h>
#include <INLINE_C.H>
#include <GTEMAC.H>
#include <game/model/mesh.h>
#include <versus/core/scratch.h>

/* The module's constants, then its switch tables. */
RODATA(0x800118c4, 0x670)

/* The same scale on the three axes. */
#define SCALE(e, s) (e)->scale.vx = (e)->scale.vy = (e)->scale.vz = (s)

/* The attack's reach, and the same as its height. */
#define REACH(e, r)                                                            \
    (e)->reach = (r);                                                           \
    (e)->attack_height = (r) | 0x80000000

/* A frame 0-2 of the model, at random. */
#define RANDOM_FRAME(frame)                                                    \
    frame = rand() * 3 / 32768;                                                \
    if (frame > 2)                                                             \
        frame = 2

#include "../../versus/effect/effect_spawn.c"
#include "../../versus/effect/effect_move.c"
#include "../../game/gfx/vram.c"
#include "../../versus/effect/effect_update.c"
