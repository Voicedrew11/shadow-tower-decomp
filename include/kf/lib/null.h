#ifndef KF_NULL_H
#define KF_NULL_H

/* Runtime Library 4.2 STDDEF.H's constant, without the size_t, wchar_t and
 * u_* typedefs that header also carries. The modern C++ view checks the same
 * spellings against a real null pointer. */
#ifndef NULL
#ifdef __cplusplus
#define NULL nullptr
#else
#define NULL 0
#endif
#endif

#endif
