/*
 * FDAT_082.BIN: the map's handlers. Part of object fdat_082.main, after the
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
#include <game/ui/hud.h>
#include <game/sound/xa.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <game/menu/menu.h>
#include <game/creature/creature.h>

/* The scene state: 0 pending, 0xff done. */
DATA(0x801ed87c, 0x4, ".bss")
int fdat_801ed87c;

/* Sets up the area: the scene is pending unless table A entry 48 is dying
 * or record 0's stream counter has started. */
ADDRESS(0x801ed4a0, 0x58)
void map_restore_progress(void)
{
    Creature *e = &vis_table_a.entries[48];
    CreatureType *r = &vis_table_a.types[0];

    if (e->state != CREATURE_STATE_GONE && game_progress.talk_counts[r->talk_id] == 0)
        fdat_801ed87c = 0;
    else
        fdat_801ed87c = 0xff;
}

/* While pending: ends the scene once entry 48 is beaten, and turns it into
 * item 0x116 once record 0's stream counter reaches 1. */
ADDRESS(0x801ed4f8, 0x90)
void map_update_events(void)
{
    Creature *e = &vis_table_a.entries[48];
    CreatureType *r = &vis_table_a.types[0];

    if (fdat_801ed87c == 0) {
        if (e->hp == 0)
            fdat_801ed87c = 0xff;
        if (game_progress.talk_counts[r->talk_id] == 1) {
            creature_drop_item(e, 0x116);
            creature_fade_out_despawn(e);
            fdat_801ed87c = 0xff;
        }
    }
}
