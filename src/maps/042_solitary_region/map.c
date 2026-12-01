/*
 * FDAT_042.BIN as one translation unit (WIP module): its handler table,
 * the 21 functions every overlay starts with (src/maps/common/creature_actions.c,
 * creature_commands.c, creature_scenes.c), then its map handlers through its
 * own move picker. One object, because the picker's switch table is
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

void map_update_events();
void map_restore_progress();
void map_pick_creature_move();
void map_step_creature();

const FdatHeader fdat_header = {
    0x9,
    {
        map_hook_none, map_update_events, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_pick_creature_move, map_step_creature, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
    },
    0x3c,
};

#include "../common/creature_actions.c"
#include "../common/creature_commands.c"
#include "../common/creature_scenes.c"

/* The scene state: -1 armed, 0 idle. */
DATA(0x801ed96c, 0x4, ".bss")
int fdat_801ed96c;

void map_spawn_rising_creature(void);

/* Plays the scene once door 19 of table B is raised past 0xa00, unless
 * flag 1 is set. */
ADDRESS(0x801ed4a0, 0x60)
void map_update_events(void)
{
    AreaObject *door = &vis_table_b.entries[19];

    if (!game_progress.event_flags.bit.f1 && door->anim_frame > 0xa00 && fdat_801ed96c == -1)
        map_spawn_rising_creature();
}

/* Sets up the area: table A entry 32 by flag 1, and arms the scene. */
ADDRESS(0x801ed500, 0x68)
void map_restore_progress(void)
{
    Creature *e = &vis_table_a.entries[32];

    if (e->spawn_chance == 0xff) {
        fdat_801ed96c = 0;
        return;
    }
    if (!game_progress.event_flags.bit.f1) {
        e->spawn_chance = 0;
        fdat_801ed970 = 0;
    } else {
        e->spawn_chance = 100;
        fdat_801ed970 = 0xff;
    }
    fdat_801ed96c = -1;
}

/*
 * The entry's move picker, creature_pick_move with one difference: the headings
 * stay as they are when no script was picked.
 */
ADDRESS(0x801ed568, 0x24c)
void map_pick_creature_move(void)
{
    Creature *e = vis_table_a.current;
    u16 wall;
    int d;
    short x;
    short z;
    short dx;
    short dz;

    if (e->script_state == 0xf0 || e->script_state == 0)
        return;
    creature_choose_action();
    if (!creature_pick_weighted_script())
        return;
    switch (e->action) {
    case CREATURE_ACTION_TURN_AWAY:
        wall = e->wall_heading;
        if ((short)wall == 0x7fff) {
            e->unk5A = e->target_heading = (e->player_heading + 2048) & 0xfff;
        } else {
            d = (((e->player_heading + 2048) & 0xfff) - wall + 1024) & 0xfff;
            if (d < 1024 || d > 3072)
                e->unk5A = e->target_heading = (wall + 3072) & 0xfff;
            else
                e->unk5A = e->target_heading = (wall + 1024) & 0xfff;
        }
        break;
    case 2:
    case 4:
    case 16:
    case 32:
        e->unk5A = e->target_heading = e->player_heading;
        break;
    default:
        e->unk5A = e->target_heading = e->rotation.vy;
        break;
    }
    if (e->action != CREATURE_ACTION_TURN_AWAY)
        e->wall_heading = 0x7fff;
    if (vis_records[e->block].heading_bias_x != 0 || vis_records[e->block].heading_bias_z != 0) {
        x = rcos(e->target_heading - 1024) >> 5;
        z = rsin(e->target_heading - 1024) >> 5;
        dx = x + vis_records[e->block].heading_bias_x;
        dz = z + vis_records[e->block].heading_bias_z;
        e->target_heading = (ratan2(dz, dx) + 1024) & 0xfff;
        x = rcos(e->unk5A) >> 5;
        z = rsin(e->unk5A) >> 5;
        dx = x + vis_records[e->block].heading_bias_x;
        dz = z + vis_records[e->block].heading_bias_z;
        e->unk5A = ratan2(dz, dx);
    }
}
