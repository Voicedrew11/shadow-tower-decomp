/*
 * FDAT_022.BIN: the map's handlers. Part of object fdat_022.main, after the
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

/* The scene state: 0 pending, 1 ready, 0xff done (flag 25). */
DATA(0x801edad0, 0x4, ".bss")
int fdat_801edad0;

void map_hand_over_item(void);

/* Sets up the area: done when flag 25 is set, ready once record 6's stream
 * counter reached 2, else table A entries 48 and 49 set up for the scene. */
ADDRESS(0x801ed4a0, 0x74)
void map_restore_progress(void)
{
    Creature *e48 = &vis_table_a.entries[48];
    Creature *e49 = &vis_table_a.entries[49];
    CreatureType *r = &vis_table_a.types[6];

    if (game_progress.event_flags.bit.f25 == 1) {
        fdat_801edad0 = 0xff;
    } else if (game_progress.talk_counts[r->talk_id] == 2) {
        fdat_801edad0 = 1;
    } else {
        e49->status.bytes[3] = 1;
        e48->spawn_chance = 0;
        fdat_801edad0 = 0;
    }
}

/* Once the viewer stands on record 0x27, entry 49 leaves and entry 48 is
 * marked; when record 2's stream counter reaches 3 the scene plays. */
ADDRESS(0x801ed514, 0xe8)
void map_update_events(void)
{
    Creature *e48 = &vis_table_a.entries[48];
    CreatureType *r = &vis_table_a.types[2];
    Creature *e49 = &vis_table_a.entries[49];

    if (fdat_801edad0 == 0 && viewer.block == 0x27) {
        creature_force_talk(e49, 0, 0);
        creature_force_talk(e49, 0, 0);
        creature_fade_out_despawn(e49);
        e48->spawn_chance = 100;
        fdat_801edad0 = 1;
    }
    if (fdat_801edad0 == 1 && game_progress.talk_counts[r->talk_id] == 3) {
        viewer.state = VIEWER_STATE_SCRIPTED;
        map_hand_over_item();
        fdat_801edad0 = 0xff;
        viewer.state = VIEWER_STATE_NORMAL;
    }
}
