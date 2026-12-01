#ifndef KF_PSYQ_DIVPOLY_H
#define KF_PSYQ_DIVPOLY_H

/*
 * LIBGTE's recursive polygon subdivision (LIBGTE.LIB DIVFT3A..DIVGT4A).
 * Runtime Library 4.2's LIBGTE.H carries these prototypes inside a comment,
 * so they are declared here as that block spells them. Each returns the
 * primitive pointer past the last primitive it wrote.
 */
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>

#if defined(__cplusplus)
extern "C" {
#endif

extern u_long *RCpolyF3(POLY_F3 *s, DIVPOLYGON3 *divp);
extern u_long *RCpolyF4(POLY_F4 *s, DIVPOLYGON4 *divp);
extern u_long *RCpolyFT3(POLY_FT3 *s, DIVPOLYGON3 *divp);
extern u_long *RCpolyFT4(POLY_FT4 *s, DIVPOLYGON4 *divp);
extern u_long *RCpolyG3(POLY_G3 *s, DIVPOLYGON3 *divp);
extern u_long *RCpolyG4(POLY_G4 *s, DIVPOLYGON4 *divp);
extern u_long *RCpolyGT3(POLY_GT3 *s, DIVPOLYGON3 *divp);
extern u_long *RCpolyGT4(POLY_GT4 *s, DIVPOLYGON4 *divp);

#if defined(__cplusplus)
}
#endif

#endif
