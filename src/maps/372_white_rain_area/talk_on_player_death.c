/*
 * FDAT_372.BIN: the handlers retail links after the shared
 * creature_step_script.c. Object fdat_372.talk_on_player_death, a
 * translation unit of its own.
 */
#include <kf/lib/address.h>
#include <game/world/vis.h>
#include <maps/fdat.h>
#include <game/menu/menu.h>

/* In area 1, while flag 20 is clear, hands table A entry 32 to its exit once
 * its record's stream counter has started. */
ADDRESS(0x801ed9b4, 0x88)
void map_talk_on_player_death(void) {
    Creature *e;
    CreatureType *r;

    e = &vis_table_a.entries[32];
    r = &vis_table_a.types[5];
    if (game_progress.talk_counts[r->talk_id] != 0 && !(game_progress.event_flags.word >> 20 & 1) &&
            vis_table_a.zone == 1) {
        game_progress.talk_counts[r->talk_id] = 2;
        e->flags |= CREATURE_FLAG_TALKS;
        creature_force_talk(e, 1, 1);
    }
}
