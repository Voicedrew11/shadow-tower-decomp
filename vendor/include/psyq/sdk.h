#ifndef KF_PSYQ_H
#define KF_PSYQ_H

/*
 * Single entry point for the Runtime Library 4.2 graphics and system
 * headers, in the order their types need (sys/types.h first). Include this
 * instead of hand-rolled externs to get the real library prototypes and
 * types.
 *
 * LIBSND and LIBCD stay in psyq/audio.h so their declarations are limited
 * to audio/CD users. KERNEL and the BIOS file interfaces stay in
 * psyq/kernel.h, which includes LIBAPI.H (through the case-sensitive
 * vendor/include/kernel.h shim) and declares the few entry points LIBAPI.H
 * omits. C runtime declarations stay
 * in psyq/libc.h so only their callers include MEMORY.H and MALLOC.H.
 */
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>

/* REG.OBJ exports this helper, but Runtime Library 4.2's LIBGTE.H omits it.
 * The second pointer is inherited from the King's Field (SLPS-00017)
 * callers; no Shadow Tower source calls it. */
extern void ReadSZ2(long *depth, long *unused_depth);

#endif
