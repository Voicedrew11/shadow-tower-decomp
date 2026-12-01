/*
 * A fighter's attacks and walking moves. One
 * translation unit: retail keeps fighter_update's switch table (0x800118a8)
 * eight-byte aligned after effect_spawn_attack's (0x80011588, 0x31c bytes), as
 * cc1 aligns each table within one object's read-only data, while the
 * next object's constants (0x800118c4) need no such alignment. -G8: the
 * walking moves' pad words are $gp-relative statics.
 */
/* effect_attack.c declares fighter_apply_attack_hit as retail calls it here. */
#define VS_APPLY_ATTACK_HIT_PROMOTED
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/effect/effect.h>
#include <versus/core/data.h>
#include <versus/core/buffer.h>
#include <versus/effect/effect.h>
#include <versus/core/pad.h>
#include <versus/core/funcs.h>

/* The module's switch tables. */
RODATA(0x80011588, 0x33c)

#include "../../versus/effect/effect_attack.c"
#include "../../versus/fighter/fighter_control.c"
