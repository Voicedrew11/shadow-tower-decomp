/*
 * FDAT_242.BIN's handler table and the state its handlers share: the first
 * source of fdat_242.main, which goes on with the 21 functions every overlay
 * starts with (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), the shared creature_pick_move.c,
 * its later handlers (step_creature.c), in that order (config/units.toml).
 * One object, because creature_pick_move's switch table is 8-aligned after
 * creature_run_script_command's in the same read-only run.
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

RODATA(0x801eb560, 0x28c)

/* Frames the texture animation has run (map_wind_down_texanims). */
DATA(0x801ee0b0, 0x4, ".bss")
static int fdat_801ee0b0;

/* The exit scene state: 3 once the animation ends, 4 played. */
DATA(0x801ee0b4, 0x4, ".bss")
int fdat_801ee0b4;

/* The gate scene state: 2 armed, 3 opened by using item 0x10e. */
DATA(0x801ee0b8, 0x4, ".bss")
int fdat_801ee0b8;

/* The texture animation: 1 to start, 2 to move the finished pages, 0 done. */
DATA(0x801ee0bc, 0x4, ".bss")
int fdat_801ee0bc;

void map_restore_progress();
void map_update_events();
void map_use_item_advance_scene(short id);
void map_step_creature();
void map_talk_on_player_death();

const FdatHeader fdat_header = {
    0x1d,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        (AreaHook)map_use_item_advance_scene, map_talk_on_player_death, map_hook_none, map_hook_none,
        creature_pick_move, map_step_creature,
        {
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none, map_hook_none, map_hook_none,
            map_hook_none, map_hook_none,
        },
    },
    0x50,
};
