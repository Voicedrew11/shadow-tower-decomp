/*
 * The first own handler of FDAT_442.BIN, FDAT_452.BIN, FDAT_462.BIN and
 * FDAT_472.BIN: one body at the same address in all four, listed in each
 * overlay's main unit after its 21 common functions. The scene state it
 * clears (fdat_801ed8c4, named after FDAT_442.BIN's address) is the first
 * static word of the map's header.c, earlier in the same unit.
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

/* Resets the map scene: the viewer's slots, pitch and the scene state. */
ADDRESS(0x801ed420, 0x34)
void map_enter_shop(void)
{
    game_progress.warp_back_request = 0;
    viewer.state = VIEWER_STATE_SHOP;
    viewer.view_rot.vx = 0;
    viewer.action_timers.halves[0] = -1;
    viewer.action_timers.halves[1] = -1;
    fdat_801ed8c4 = 0;
}
