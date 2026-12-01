/*
 * FDAT_202.BIN as one translation unit (WIP module): its handler table,
 * the 21 functions every overlay starts with (src/maps/common/creature_actions.c,
 * creature_commands.c, creature_scenes.c), then its map handlers through the
 * shared creature_pick_move. One object, because creature_pick_move's switch table
 * is 8-aligned after creature_run_script_command's in the same read-only run.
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
#include <game/world/lighting.h>
#include <game/menu/menu.h>
#include <LIBGPU.H>

/* A word no handler touches; it keeps the scene word four bytes off the code. */
DATA(0x801eda04, 0x4, ".bss")
static int fdat_801eda04;

/* 0xff once door 33 of table B is open. */
DATA(0x801eda08, 0x4, ".bss")
static int fdat_801eda08;

void map_restore_progress();
void map_update_switch_objects();

const FdatHeader fdat_header = {
    0x19,
    {
        map_hook_none, map_update_switch_objects, map_hook_none, map_hook_none,
        map_hook_none, map_restore_progress, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        creature_pick_move, creature_step_script, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
        map_hook_none, map_hook_none, map_hook_none, map_hook_none,
    },
    0x4c,
};

#include "../common/creature_actions.c"
#include "../common/creature_commands.c"
#include "../common/creature_scenes.c"

/* Sets up the area by door 33: once it is open, retires every table B entry
 * of records 0x29, 0x2b and 0x94; the lighting of area 20 unless flag 18 is
 * set. */
ADDRESS(0x801ed4a0, 0xc0)
void map_restore_progress(void)
{
    AreaObject *door = &vis_table_b.entries[33];
    AreaObject *b;
    int i;

    if (door->state == 0xff) {
        b = vis_table_b.entries;
        i = 240;
        while (i--) {
            if (b->type == 0x29 || b->type == 0x2b || b->type == 0x94)
                b->kind = OBJECT_KIND_NONE;
            b++;
        }
        fdat_801eda08 = 0xff;
        if (!game_progress.event_flags.bit.f18)
            lighting.area_mode[20] = 0x41;
    } else {
        fdat_801eda08 = 0;
        if (!game_progress.event_flags.bit.f18)
            lighting.area_mode[20] = 0x22;
    }
}

/*
 * Table B entry 33 (a switch) state 0xff turns the area's table B entries
 * off: kinds 0x29, 0x2b and 0x94 stop (0x94 also loses its scale), 0xaf is
 * unlinked; state 0 turns them back on. Without flag 18 the lighting of
 * area 20 follows.
 *
 * The kind-0x94 arm of the second loop stores its state twice. The repeat
 * leaves no instruction (reload's cse drops a store of a register into a
 * byte that already holds it), but it is a second use of the hoisted 2,
 * which is what puts 2, 5 and -1 in $a1, $a2 and $a3. Any place between
 * the first store and the flags gives the same bytes.
 */
ADDRESS(0x801ed560, 0x1b0)
void map_update_switch_objects(void)
{
    AreaObject *sw = &vis_table_b.entries[33];
    int i;

    if (fdat_801eda08 == 0 && sw->state == 0xff) {
        AreaObject *b;
        for (i = 239, b = vis_table_b.entries; i != -1; i--, b++) {
            if (b->type == 0x29 || b->type == 0x2b || b->type == 0x94) {
                b->kind = OBJECT_KIND_NONE;
                if (b->type == 0x94) {
                    b->scale.vx = 0;
                    b->scale.vy = 0;
                    b->scale.vz = 0;
                }
            } else if (b->type == 0xaf) {
                b->kind = OBJECT_KIND_NONE;
                b->type = 0xffff;
            }
        }
        fdat_801eda08 = 0xff;
        if (!(game_progress.event_flags.word >> 18 & 1))
            lighting.area_mode[20] = 0x41;
    } else if (fdat_801eda08 == 0xff && sw->state == 0) {
        AreaObject *b;
        for (i = 239, b = vis_table_b.entries; i != -1; i--, b++) {
            if (b->type == 0x29)
                b->kind = 3;
            if (b->type == 0x2b)
                b->kind = 5;
            if (b->type == 0x94) {
                b->kind = 2;
                b->state = 0;
                b->scale.vx = 0;
                b->scale.vy = 0;
                b->scale.vz = 0;
                b->kind = 2;
                b->draw_flags = 5;
                b->flags |= 0x40;
                b->kind_data.b[0] = 0;
            }
        }
        fdat_801eda08 = 0;
        if (!(game_progress.event_flags.word >> 18 & 1))
            lighting.area_mode[20] = 0x22;
    }
}

#include "../common/creature_pick_move.c"
#include "../common/creature_step_script.c"
