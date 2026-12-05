#ifndef KF_PORT_HOOK_H
#define KF_PORT_HOOK_H

/*
 * A point where a port observes the game: KF_PORT_HOOK(name, args...) marks
 * a moment the port's renderer (or other host code) wants to know about,
 * such as the start of a new picture. The retail build expands it to nothing,
 * so each site compiles as before. A port supplies its own copy of this
 * header (searched before include/), as with kf/lib/abi.h, and maps `name`,
 * an identifier, to a function of its own (port_hook_<name>); `args` are
 * expressions evaluated only in the port.
 *
 * A hook only observes: it never returns early, changes its arguments or
 * otherwise alters what the game does next, so the game behaves the same
 * with or without it.
 *
 * The GNU spelling `args...` is used because the retail preprocessors (GCC
 * 2.5.7 to 2.7.2) do not accept C99's `...`/__VA_ARGS__; a call with only the
 * name, KF_PORT_HOOK(frame_begin), is fine.
 */
#define KF_PORT_HOOK(name, args...)

#endif
