#ifndef KF_STDARG_H
#define KF_STDARG_H

/*
 * Variable-argument access, inherited from the King's Field (SLPS-00017)
 * project, where va_arg's read-then-advance form matched that game's retail
 * readers. These are the classic Unix varargs macros: va_start addresses
 * the word after the last named argument and va_arg loads through the
 * cursor before advancing it. This header shadows Runtime Library 4.2's
 * STDARG.H (vendor/include is searched first), whose va_arg advances the
 * cursor before reading back and whose va_list is void *. In Shadow Tower
 * only player_fire_magic_shot uses it, and only va_start (it puts `kind`
 * in its home slot); no source calls va_arg, so retail does not decide
 * between the two forms. The header spelling the original used is unknown.
 * Modern checking compilers use their own builtins so the ABI stays correct
 * off-target and the lvalue cast never reaches them.
 */
/* The pinned preprocessor runs with -undef, so the branch keys on the
 * feature-test operator modern compilers expose regardless of -undef. */
#if defined(__cplusplus) || defined(__has_builtin)
typedef __builtin_va_list va_list;
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)
#else
typedef char *va_list;
#define __va_rounded_size(type) \
    (((sizeof (type) + sizeof (int) - 1) / sizeof (int)) * sizeof (int))
#define va_start(ap, last) \
    (ap = ((char *) &(last) + __va_rounded_size (last)))
#define va_arg(ap, type) (*((type *) (ap))++)
#define va_end(ap)
#endif

#endif
