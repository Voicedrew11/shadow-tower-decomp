/*
 * FDAT_382.BIN's handler table and the state its handlers share: the first
 * source of fdat_382.main, which goes on with the 21 functions every overlay
 * starts with (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), in that order
 * (config/units.toml). One object, because the picker's switch table is
 * 8-aligned after creature_run_script_command's in the same read-only run.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <psyq/libc.h>
#include <game/cd/cd.h>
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

/* 1 when entries 0..2 and 32 stand (flags 21..23). */
DATA(0x801edafc, 0x4, ".bss")
static int fdat_801edafc;

/* 0xff once the scene ran (record 1's stream counter 2). */
DATA(0x801edb00, 0x4, ".bss")
static int fdat_801edb00;

/* Table A entry 32 beaten: 0, 1 this visit, 0xff gone (flag 24). */
DATA(0x801edb04, 0x4, ".bss")
static int fdat_801edb04;

void map_restore_progress();
void map_update_events();
void map_pick_creature_move();
void map_step_creature();
void map_talk_on_player_death();

const FdatHeader fdat_header = {
    0x2b,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_talk_on_player_death, map_hook_none, map_hook_none,
        map_pick_creature_move, map_step_creature,
        {
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none,
        },
    },
    0x5e,
};
