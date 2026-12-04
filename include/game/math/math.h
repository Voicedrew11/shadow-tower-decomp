/*
 * ST.EXE vector, matrix and angle helpers (src/game/math/math.c) and the
 * view cone test (src/game/math/view.c).
 */
#ifndef ST_MATH_H
#define ST_MATH_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/world/lighting.h>

/* src/game/math/math.c */
int angle_step_toward(int angle, int to, int step);
int math_step_toward(int v, int to, int step);
int angle_turn_speed(int angle, int heading, int speed, int accel, int decay);
void matrix_quarter_turns_y(MATRIX *m, MATRIX *out);
void lighting_quarter_turn_matrix(StLight *light, StLightMatrix *out, int index);
void matrix_rot_x(short angle, MATRIX *out);
void matrix_rot_y(short angle, MATRIX *out);
void matrix_rot_z(short angle, MATRIX *out);
void matrix_rot_yxz(SVECTOR *rot, MATRIX *out);
void matrix_rot_xzy(SVECTOR *rot, MATRIX *out);
void vector_from_angles(SVECTOR *rot, SVECTOR *out);
void vector_from_angles_zyx(SVECTOR *rot, SVECTOR *out);
void vector_rotate(SVECTOR *rot, SVECTOR *v, VECTOR *out);
void vector_scale_xy(short scale, long *v);
void vector_scale(int scale, SVECTOR *v);
int angle_within(int angle, int heading, int range);
int angle_is_after(int a, int b);
int angle_signed_greater(int a, int b);
int angle_from_xz(int dx, int dz);
int vector_length_xz(int dx, int dz);
int vector_length_xyz(int x, int y, int z);
void vector_to_angles(int dx, int dy, int dz, SVECTOR *out);
void vector_to_angles_ratan2(int dx, int dy, int dz, SVECTOR *out);
int vector_distance_xz_within(VECTOR *p, int x, int y, int z, int range, int above, int below);
int vector_distance_xz_within_rev(VECTOR *p, int x, int y, int z, int range, int above, int below);
int vector_sphere_distance(VECTOR *a, int ra, VECTOR *b, int rb, int height);
int math_random(int n);
int math_random_signed(int n);
int math_lerp(int from, int to, int t);
int angle_lerp(int from, short to, int t);
void matrix_lerp(StLightMatrix *a, StLightMatrix *b, StLightMatrix *out, short t);
void vector_add_scaled(VECTOR *p, SVECTOR *v, int s, VECTOR *out);
int svector_distance_to_segment(SVECTOR *p, SVECTOR *a, SVECTOR *b);
int vector_distance_to_segment(VECTOR *p, VECTOR *a, VECTOR *b);

/* src/game/math/view.c */
int view_point_in_near_cone(void);

/* 0x8008809c: the unit z vector vector_from_angles_zyx turns (load data, owner
 * unknown; src/game/cd/image_stream.c's data run holds it). */
extern SVECTOR unit_vector_z;

#endif
