/*
 * FDAT_232.BIN: the handlers retail links after the shared
 * creature_step_script.c. Object fdat_232.talk_on_player_death, a
 * translation unit of its own.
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

/* In area 3, while flag 28 is clear, hands table A entry 32 to its exit once
 * its record's stream counter has reached 2. */
ADDRESS(0x801edb08, 0x8c)
void map_talk_on_player_death(void)
{
    Creature *e;
    CreatureType *r;

    e = &vis_table_a.entries[32];
    r = &vis_table_a.types[12];

    if (game_progress.talk_counts[r->talk_id] >= 2 && !(game_progress.event_flags.word >> 28 & 1)
        && vis_table_a.zone == 3) {
        game_progress.talk_counts[r->talk_id] = 3;
        e->flags |= CREATURE_FLAG_TALKS;
        creature_force_talk(e, 1, 1);
    }
}
