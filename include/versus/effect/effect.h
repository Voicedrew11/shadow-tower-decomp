/*
 * VS.EXE effect pool. The definition and effect records are ST.EXE's
 * (game/effect/effect.h); VS's pool at 0x801ce698 holds 96 definitions (ST: 176)
 * before the same 128 effects and the interpreter's current ones.
 */
#ifndef VS_EFFECT_H
#define VS_EFFECT_H

#include <kf/lib/types.h>
#include <kf/lib/offsetof.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/effect/effect.h>

typedef struct {
    StEffectDef defs[96];
    StEffect slots[ST_EFFECT_SLOTS]; /* 0x900 */
    StEffectDef *def;    /* 0x3500: the current effect's definition */
    StEffect *cur;       /* 0x3504: the effect being run */
    int index;           /* 0x3508: its slot index */
} VsEffects;

/* Layout check: the offset the code proves. */
typedef char VsEffectsCurAt0x3504[offsetof(VsEffects, cur) == 0x3504 ? 1 : -1];

extern VsEffects vs_effects;

/* src/versus/effect/effect.c: a free effect slot, or NULL */
StEffect *effect_alloc(void);
/* src/versus/effect/effect_emit.c: an empty stand-in for ST.EXE's effect_emit */
void effect_emit(u_long flags, int kind, StEffectDef *def, int arg, VECTOR *pos);
/* VS's effect attack (ST effect_attack's place; src/versus/effect/effect_hit.c) */
int effect_reaches_opponent(int arg0, u_long height);
/* src/versus/effect/effect_spawn.c: spawns an effect for fighter n's attack
 * (ST.EXE's effect_spawn); the StEffect or NULL */
StEffect *effect_spawn(int n, u8 attack, u8 flags, u8 kind, VECTOR *pos, SVECTOR *dir, ...);
/* src/versus/effect/effect_update.c: the per-kind effect update (ST effect_update's place) */
void effect_update(void);

#endif
