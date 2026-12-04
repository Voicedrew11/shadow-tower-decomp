/*
 * FDAT_272.BIN's handler table and the state its handlers share: the first
 * source of fdat_272.main, which goes on with the 21 functions every overlay
 * starts with (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), in that order
 * (config/units.toml). One object: the blend reads map_update_events's RECT
 * initializer (cc1 pools one copy of equal constants), the read-only run is
 * one pool, and the scene words are consecutive statics.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/cd/cd.h>
#include <game/gfx/gfx.h>
#include <game/anim/anim.h>
#include <game/sound/sound.h>
#include <game/core/data.h>
#include <game/ui/hud.h>
#include <game/sound/xa.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <LIBGPU.H>
#include <game/menu/menu.h>
#include <game/world/lighting.h>

RODATA(0x801eb560, 0x27c)

/* A palette word: two 15-bit colours and their mask bits. */
typedef struct {
    u32 r0 : 5, g0 : 5, b0 : 5, s0 : 1;
    u32 r1 : 5, g1 : 5, b1 : 5, s1 : 1;
} ClutPair;

/* Table A entries that must all be beaten for flag 13 (map_update_events). */
DATA(0x801ef504, 0x18, ".data")
static int fdat_801ef504[6] = {16, 17, 18, 19, 20, 21};

/* Steps of the blend left; at 32 the two rows are read first. */
DATA(0x801ef51c, 0x4, ".data")
static int fdat_801ef51c = 32;

DATA(0x801ef520, 0x200, ".bss")
static ClutPair fdat_801ef520[128];

DATA(0x801ef720, 0x200, ".bss")
static ClutPair fdat_801ef720[128];

DATA(0x801ef920, 0x4, ".bss")
static int fdat_801ef920;

DATA(0x801ef924, 0x4, ".bss")
static int fdat_801ef924;

DATA(0x801ef928, 0x4, ".bss")
static int fdat_801ef928;

DATA(0x801ef92c, 0x4, ".bss")
static int fdat_801ef92c;

DATA(0x801ef930, 0x4, ".bss")
static int fdat_801ef930;

DATA(0x801ef934, 0x4, ".bss")
static int fdat_801ef934;

DATA(0x801ef938, 0x4, ".bss")
static int fdat_801ef938;

DATA(0x801ef93c, 0x4, ".bss")
static int fdat_801ef93c;

void map_update_events();
void map_restore_progress();
void map_pick_creature_move();
void map_step_creature();
void map_object_take_equipment();
void map_use_item_on_creature(short id);

const FdatHeader fdat_header = {
    0x20,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_object_take_equipment, map_hook_none, map_hook_none,
        (AreaHook)map_use_item_on_creature, map_hook_none, map_hook_none, map_hook_none,
        map_pick_creature_move, map_step_creature,
        {
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none,
        },
    },
    0x53,
};
