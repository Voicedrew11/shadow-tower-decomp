#ifndef KF_OFFSETOF_H
#define KF_OFFSETOF_H

#include <kf/lib/null.h>
#include <kf/lib/types.h>

/* ANSI C's offsetof, which Runtime Library 4.2 STDDEF.H omits. The pinned GCC folds a
 * member address of the null object; C++ needs the builtin constant form, and
 * newer C compilers take it too (Clang folds the null-object form only as an
 * extension). The retail build and the audits preprocess with -undef. */
#ifndef offsetof
#if defined(__cplusplus) || (defined(__GNUC__) && __GNUC__ > 2)
#define offsetof(type, member) __builtin_offsetof(type, member)
#else
#define offsetof(type, member) ((u32)&((type *)NULL)->member)
#endif
#endif

#endif
