#ifndef KF_OFFSETOF_H
#define KF_OFFSETOF_H

#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <kf/lib/offsetof.h>

/* ANSI C's offsetof, which Runtime Library 4.2 STDDEF.H omits. The pinned GCC folds a
 * member address of the null object; C++ needs the builtin constant form, and
 * newer C compilers take it too (Clang folds the null-object form only as an
 * extension). The retail build and the audits preprocess with -undef. */
#ifndef offsetof
#if defined(__cplusplus) || (defined(__GNUC__) && __GNUC__ > 2)
#define offsetof(type, member) __builtin_offsetof(type, member)
#else
#define offsetof(type, member) ((u32) & ((type *)NULL)->member)
#endif
#endif

/* Static layout checks: typedefs only, so they emit no code or data, and a
 * failed check is an array of negative size.
 * KF_LAYOUT holds on every target: the struct's layout is the same wherever
 * s8..u32 have their fixed widths.
 * KF_RETAIL_LAYOUT pins a retail PS1 offset or size of a struct that holds
 * pointers or the SDK's long types (VECTOR, u_long words): it is checked
 * where a pointer is 4 bytes, as on the PlayStation, and passes on a 64-bit
 * target, whose layout of those structs is its own. */
#define KF_LAYOUT(name, cond) typedef char name[(cond) ? 1 : -1]
#define KF_RETAIL_LAYOUT(name, cond) typedef char name[(cond) || sizeof(void *) != 4 ? 1 : -1]

#endif
