/*
 * FDAT_092.BIN's handler table and the state its handlers share: the first
 * source of fdat_092.main, which goes on with the 21 functions every overlay
 * starts with (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), the shared creature_pick_move.c,
 * in that order (config/units.toml). One object, because the picker's switch
 * table is 8-aligned after creature_run_script_command's in the same
 * read-only run and the eight scene words are consecutive statics.
 * creature_step_script.c, offer_item.c follow as objects of their own.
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
#include <game/menu/menu.h>
#include <game/world/lighting.h>

RODATA(0x801eb560, 0x24c)

/* 0xff once the gate scene (flag 44) ran. */
DATA(0x801edf54, 0x4, ".bss")
static int fdat_801edf54;

/* 0xff once table B entries 5/6 are open (flag 46). */
DATA(0x801edf58, 0x4, ".bss")
static int fdat_801edf58;

/* 0xff once table B entries 7/8 are open (flag 45). */
DATA(0x801edf5c, 0x4, ".bss")
static int fdat_801edf5c;

/* 1 once both pairs are open, 0xff after the lighting change. */
DATA(0x801edf60, 0x4, ".bss")
static int fdat_801edf60;

/* Table A entry 39's stage: 0 asleep, 1 rising, 2 sinking, 0xff done. */
DATA(0x801edf64, 0x4, ".bss")
static int fdat_801edf64;

/* Table A entry 38's stage, as fdat_801edf64. */
DATA(0x801edf68, 0x4, ".bss")
static int fdat_801edf68;

/* Entry 39's resting height. */
DATA(0x801edf6c, 0x4, ".bss")
static int fdat_801edf6c;

/* Entry 38's resting height. */
DATA(0x801edf70, 0x4, ".bss")
static int fdat_801edf70;

void map_restore_progress();
void map_update_events();

const FdatHeader fdat_header = {
    0xe,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        creature_pick_move, creature_step_script,
        {
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none,
        },
    },
    0x41,
};
