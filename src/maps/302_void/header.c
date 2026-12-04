/*
 * FDAT_302.BIN's handler table and the state its handlers share: the first
 * source of fdat_302.main, which goes on with the 21 functions every overlay
 * starts with (src/maps/common/creature_actions.c, creature_commands.c,
 * creature_scenes.c), its handlers (map.c), the shared creature_pick_move.c,
 * its later handlers (step_creature.c), in that order (config/units.toml).
 * One object, because creature_pick_move's switch table is 8-aligned after
 * creature_run_script_command's in the same read-only run.
 */
#include <kf/lib/address.h>
#include <maps/fdat.h>

RODATA(0x801eb560, 0x24c)

/* 1 while table B entries 1..6 are all open (flags 16, 18, 20, 24, 27,
 * 28). */
DATA(0x801ee46c, 0x4, ".bss")
static int fdat_801ee46c;
/* The viewer's progress through the hall (0..3). */
DATA(0x801ee470, 0x4, ".bss")
static int fdat_801ee470;
/* Entry 0's dying scene: 0, 1 dying, 2 due, 0xff done. */
DATA(0x801ee474, 0x4, ".bss")
static int fdat_801ee474;
/* Table A entry 3 beaten: 0, 1 this visit, 0xff gone. */
DATA(0x801ee478, 0x4, ".bss")
static int fdat_801ee478;
/* Table A entry 5's walk: 0, 1 walking, 0xff gone. */
DATA(0x801ee47c, 0x4, ".bss")
static int fdat_801ee47c;
/* Table A entry 5's stage: 0, 1 hit, 2 fleeing, 3 beaten, 0xff gone. */
DATA(0x801ee480, 0x4, ".bss")
static int fdat_801ee480;

const FdatHeader fdat_header = {
    35,
    {
            map_hook_none,
            map_update_events,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_restore_progress,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_hook_none,
            map_talk_on_player_death,
            map_hook_none,
            map_hook_none,
            creature_pick_move,
            map_step_creature,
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
    86,
};
