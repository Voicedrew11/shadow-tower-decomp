#ifndef KF_PSYQ_CONVERT_H
#define KF_PSYQ_CONVERT_H

#include <CONVERT.H>

/* Runtime Library 4.2 CONVERT.H declares atoi(char *), which C++ will not
 * call with a const string. */
#if defined(__cplusplus)
extern int atoi(const char *string);
#endif

#endif
