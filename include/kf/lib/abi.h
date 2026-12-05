#ifndef KF_ABI_H
#define KF_ABI_H

/*
 * What the PS1's calling convention and 32-bit pointers decide in a few
 * functions, spelled so the retail build compiles them as before. Each macro
 * expands to exactly what the source spelled before it was introduced. A port
 * to a host with another calling convention or 64-bit pointers supplies its
 * own copy of this header (searched before include/), as with
 * kf/lib/memory_layout.h.
 */

/*
 * Arguments after the last named one, read as an array of argument words:
 * retail spills the register arguments to their home slots and indexes from
 * the last named one (effect_spawn). KF_VARARGS(args, last) declares `args`;
 * KF_VARARG(args, n) is word n as an int (word 0 is `last` itself) and
 * KF_VARARG_PTR(type, args, n) the same word as a pointer.
 */
#define KF_VARARGS(args, last) int *args = (int *)&last
#define KF_VARARG(args, n) ((args)[n])
#define KF_VARARG_PTR(type, args, n) ((type)(args)[n])

/*
 * An integer type that holds an address, for a pointer retail adds to as an
 * integer (menu_equip_draw_magic_list's text base).
 */
#define KF_ADDR u32

/*
 * A pointer returned as an int whose callers only test it against zero
 * (anim_pose, anim_set_pose).
 */
#define KF_PTR_RESULT(p) ((int)(p))

/*
 * A call whose value retail's function returns by leaving it in v0 and
 * falling off the end, without a return statement (sound_play_at): an
 * explicit return would re-extend it.
 */
#define KF_RETURN_LEFT_IN_V0(call) (call)

/*
 * A pointer retail reads through even when a caller passes NULL, for a value
 * nothing then uses: on the PS1 address 0 is kernel RAM and the read is
 * harmless (ui_draw_image's CLUT, which a 16-bit image does not use;
 * menu_use_item_draw passes none).
 */
#define KF_NULL_READ(p) (p)

/*
 * The body of a loop that spins until the controller interrupt changes what
 * it polls (the card screens' "press a button" waits): on the PS1 the
 * interrupt runs meanwhile, so the loop's body is empty. A port that runs
 * the vertical blank on the game's own thread lets one pass here.
 */
#define KF_BUSY_WAIT()

/*
 * A variable retail reaches by its fixed address rather than by its name
 * (END.EXE's play_staff_roll clears its own .sbss word staff_roll_word as
 * 0x8002fd7c, with an absolute lui pair a name of the unit's small data would
 * not get). A port with its own memory layout names the variable instead.
 */
#define KF_FIXED_ADDRESS(type, address, name) ((type *)(address))

/*
 * A row a table's code reads past its end (END.EXE's play_staff_roll reads
 * staff_page_frames[7] after the last page: on the PS1 the next 8 bytes of
 * .data, LIBCD's CD register pointers). The PS1 build leaves it out, so the
 * table keeps its retail size; a port, whose data lies elsewhere, defines it.
 * It follows the table's last row, before that row's comma.
 */
#define KF_PAST_END_ROW(a, b)

/*
 * The address of a record retail forms past its table's end and never reads
 * through (effects_run points effects.def at &effects.defs[kind] for every
 * live effect; the kinds from 176 up, the drawn parts of creature spells,
 * have no definition, so on the PS1 the address lands inside effects.slots,
 * and only effect_emit reads effects.def, for kinds below 176). A port, whose
 * records there are laid out differently, gets a record that nothing may
 * read. n is the table's length.
 */
#define KF_PAST_END_ADDRESS(table, i, n) (&(table)[i])

#endif
