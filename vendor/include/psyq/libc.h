#ifndef KF_PSYQ_LIBC_H
#define KF_PSYQ_LIBC_H

/*
 * Runtime Library 4.2 C runtime interfaces. MEMORY.H, MALLOC.H and RAND.H
 * supply their declarations unchanged (RAND.H declares rand and RAND_MAX).
 * printf, exit, strcpy, strcat and strncmp are declared below with ANSI
 * signatures: 4.2 declares them in STDIO.H, STDLIB.H and STRINGS.H with
 * non-const or K&R parameters, and those headers are not included here.
 * No 4.2 header declares itoa.
 */
#include <MEMORY.H>
#include <MALLOC.H>
#include <RAND.H>

extern int printf(const char *format, ...);
extern void exit(int status);
extern char *strcpy(char *destination, const char *source);
extern char *strcat(char *destination, const char *source);
extern int strncmp(const char *left, const char *right, unsigned long count);
/* LIBC ITOA: formats value with sprintf into its own static buffer and
 * returns it (ST.EXE 0x80078ae4). */
extern char *itoa(int value);
/* LIBC exports abs. Runtime Library 4.2 declares the same prototype in
 * ABS.H, which is not included here. GCC expands it as its builtin. */
extern int abs(int value);

#if defined(__cplusplus)
extern void *memcpy(void *destination, const void *source, unsigned long size);
extern void *memset(void *destination, int value, unsigned long size);
extern void *malloc(unsigned long size);
extern void free(void *allocation);
#endif

#endif
