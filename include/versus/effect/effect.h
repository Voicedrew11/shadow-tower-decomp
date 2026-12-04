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
#include <versus/core/data.h>

typedef struct {
    StEffectDef defs[96];
    StEffect slots[ST_EFFECT_SLOTS]; /* 0x900 */
    StEffectDef *def;    /* 0x3500: the current effect's definition */
    StEffect *cur;       /* 0x3504: the effect being run */
    int index;           /* 0x3508: its slot index */
} VsEffects;

/* Layout check: the offset the code proves. */
KF_RETAIL_LAYOUT(VsEffectsCurAt0x3504, offsetof(VsEffects, cur) == 0x3504);

extern VsEffects vs_effects;

/* src/versus/effect/effect_hit.c (effect_reaches_opponent: VS's effect attack,
 * in ST effect_attack's place) */
int effect_reaches_opponent(int arg0, u_long height);

/* src/versus/effect/effect_spawn.c: spawns an effect for fighter n's attack
 * (ST.EXE's effect_spawn); the StEffect or NULL */
StEffect *effect_spawn(int n, u8 attack, u8 flags, u8 kind, VECTOR *pos, SVECTOR *dir, ...);

/* src/versus/effect/effect_update.c */
void effects_draw(void);
void effect_draw_model_part(u8 *model, VECTOR *pos, SVECTOR *rot, SVECTOR *scale, MATRIX *view,
                   u8 part, short light, u8 flags, int z);

/* src/versus/effect/sparks_burst.c */
void sparks_start_burst(int n);

/* src/versus/effect/sparks_clear.c */
void sparks_clear_all(void);

/* src/versus/effect/sparks_update.c */
void sparks_update(void);

/* src/versus/effect/effect_emit.c (effect_emit itself shares ST.EXE's
 * declaration, game/effect/effect.h) */
int effect_level_by_flag(StEffect *e);

/* src/versus/effect/effect.c */
void effect_preset_1(StEffect *e, s16 a, s16 scale, u8 b);
void effect_preset_5(StEffect *e, s16 a, s16 scale, u8 b);
void effect_preset_14(StEffect *e, s16 a, s16 yaw, int height);

/* src/versus/effect/effect_attack.c */
void effect_spawn_attack(int n, VsAttack *a);

/* src/versus/cd/cd_archive.c (VS's port of ST.EXE's effect_random_offset sits in
 * that object) */
void effect_random_offset(SVECTOR *offset, VECTOR *out, VECTOR *pos, short dy, short height);

#endif
