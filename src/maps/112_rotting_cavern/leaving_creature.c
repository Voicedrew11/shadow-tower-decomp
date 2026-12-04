/*
 * FDAT_112.BIN: the entry's exit (WIP module; a unit of its own until its neighbours in
 * the run are exact).
 */
#include <kf/lib/address.h>
#include <game/world/vis.h>
#include <game/core/data.h>
#include <maps/fdat.h>
#include <game/creature/creature.h>
#include <maps/fdat_112.h>

/* The leaving entry: animation 7 (turning to 2048 at half its speed),
 * then 1 walking along z until 323584. */
ADDRESS(0x801edb90, 0x114)
void map_step_leaving_creature(Creature *e) {
    e->anim_frame += e->anim_step;
    if (e->script_index == 7) {
        if ((short)e->anim_frame >= 4096) {
            creature_start_script(e, 1);
        } else {
            creature_turn_toward(2048, (short)e->anim_step / 2);
        }
    }

    if (e->script_index == 1) {
        if ((short)e->anim_frame >= 4096) {
            e->anim_frame = 0;
        }

        e->move_mode = 1;
        e->collision_tests &= ~0x82;
        creature_turn_toward(2048, 64);
        creature_set_velocity(e->rotation.vy - 1024, 64);
        if (e->position.vz > 323584) {
            creature_despawn(e);
            viewer.state = VIEWER_STATE_NORMAL;
        }
    }
}
