/*
 * FDAT_122.BIN: the map's handlers. Part of object fdat_122.main, after the
 * shared creature_scenes.c.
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

/* The scene state: 1 armed by flag 47, 2 played. */
DATA(0x801ed938, 0x4, ".bss")
int fdat_801ed938;

void map_spawn_creature_group(void);

/* Sets up the area: clears table A entries 32..34 and arms the scene. */
ADDRESS(0x801ed4a0, 0x44)
void map_restore_progress(void)
{
    vis_table_a.entries[32].spawn_chance = vis_table_a.entries[33].spawn_chance = vis_table_a.entries[34].spawn_chance = 0;
    if (game_progress.event_flags2.bit.f15 == 1)
        fdat_801ed938 = 1;
    else
        fdat_801ed938 = 0;
}

/* Plays the scene once the viewer stands on record 0x35. */
ADDRESS(0x801ed4e4, 0x54)
void map_update_events(void)
{
    if (fdat_801ed938 == 1 && viewer.block == 0x35) {
        map_spawn_creature_group();
        fdat_801ed938 = 2;
    }
}
