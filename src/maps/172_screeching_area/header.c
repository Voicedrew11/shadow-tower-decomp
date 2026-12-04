/*
 * FDAT_172.BIN's handler table and the state its handlers share: the first
 * source of fdat_172.main, which goes on with the 21 functions every overlay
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

/* 0 until item 0x12a is used (1), 0xff once its scene ran (flag 26). */
DATA(0x801edfd0, 0x4, ".bss")
static int fdat_801edfd0;

/* Entry 48: 0 asleep, 0xfd hit, 0xfe awake, 0xff gone (flags 29, 30). */
DATA(0x801edfd4, 0x4, ".bss")
static int fdat_801edfd4;

/* 0 until table A entry 33 is beaten, 1 then (flag 27), 0xff once it left. */
DATA(0x801edfd8, 0x4, ".bss")
static int fdat_801edfd8;

void map_restore_progress();
void map_update_events();
void map_pick_creature_move();
void map_step_creature();
void map_use_item_on_object(short id);
void map_talk_on_player_death();

const FdatHeader fdat_header = {
    0x16,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        (AreaHook)map_use_item_on_object, map_talk_on_player_death, map_hook_none, map_hook_none,
        map_pick_creature_move, map_step_creature,
        {
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none,
        },
    },
    0x49,
};
