/*
 * FDAT_452.BIN's handler table and the state its handlers share: the first
 * source of fdat_452.main, which goes on with the 21 functions every overlay
 * starts with (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), the shared map_enter_shop.c, its handlers (map.c), in
 * that order (config/units.toml). One object, so that its two scene words
 * are consecutive statics after the code.
 */
#include <kf/lib/address.h>
#include <maps/fdat.h>
#include <game/menu/menu.h>

RODATA(0x801eb560, 0x1cc)

/* A word no handler touches; it keeps the scene words four bytes off the code. */
DATA(0x801ed980, 0x4, ".bss")
static int fdat_801ed8c0 __attribute__((unused));

/* The visit state: 0 until the shopkeeper's line is picked (map_enter_shop clears it). */
DATA(0x801ed984, 0x4, ".bss")
static int fdat_801ed8c4;
/* Which line the shopkeeper says, by the viewer's state (see map_pick_shopkeeper_line). */
DATA(0x801ed988, 0x4, ".bss")
static int fdat_801ed988;

const FdatHeader fdat_header = {
    50,
    {
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_enter_shop,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_pick_shopkeeper_line,
            map_run_shop_visit,
            {
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
                    map_hook_none,
            },
    },
    101,
};
