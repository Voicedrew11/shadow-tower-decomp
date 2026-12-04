/*
 * creature_step_script, the map handler 19 FDAT overlays share (WIP). Each
 * of those overlays compiles it as an object of its own (unit
 * fdat_NNN.creature_step_script); the claim is FDAT_002.BIN's address and
 * the other overlays bind by name.
 *
 * It calls the overlay's move picker: creature_pick_move where the overlay has
 * that shared body, else the overlay's own variant (map_pick_creature_move,
 * a global of its map.c), which the unit names with its
 * FDAT_PICK_MOVE define (config/units.toml).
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
#include <maps/fdat.h>

#ifndef FDAT_PICK_MOVE
#define FDAT_PICK_MOVE creature_pick_move
#endif
void FDAT_PICK_MOVE(void);

/*
 * Steps the entry's script frame; when the step leaves the frame range
 * (forwards past 4096, backwards to 0) picks its next move, and runs the
 * current script command.
 */
ADDRESS(0x801ed6e4, 0xb0)
void creature_step_script(void)
{
    Creature *e = vis_table_a.current;

    e->anim_frame += e->anim_step;
    if (creature_step_hurt_timer(e) == 1)
        return;
    if (e->anim_step >= 0 ? (short)e->anim_frame >= 4096 : (short)e->anim_frame <= 0) {
        e->script_state = 0xff;
        FDAT_PICK_MOVE();
    }
    if (e->script != NULL) {
        creature_run_script_command(e);
        e->script_state = 0xf0;
    }
}
