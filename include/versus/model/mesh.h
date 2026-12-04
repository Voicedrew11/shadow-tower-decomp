/*
 * VS.EXE's untextured mesh faces. VS's renderers (src/versus/model/mesh.c)
 * draw flat and Gouraud faces besides ST.EXE's textured ones
 * (game/model/mesh.h): a face
 * carries its colour word (the GPU code in .cd) and byte offsets into the
 * scratchpad's normal (n*) and vertex (i*) arrays.
 */
#ifndef VS_MESH_H
#define VS_MESH_H

#include <kf/lib/types.h>
#include <kf/lib/offsetof.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>

typedef struct {
    CVECTOR rgb;
    u_short normal;
    u_short i0, i1, i2;
} VsFaceF3;

typedef struct {
    CVECTOR rgb;
    u_short normal;
    u_short i0, i1, i2, i3;
    u_short unk0e;
} VsFaceF4;

typedef struct {
    CVECTOR rgb;
    u_short n0, i0;
    u_short n1, i1;
    u_short n2, i2;
} VsFaceG3;

typedef struct {
    CVECTOR rgb;
    u_short n0, i0;
    u_short n1, i1;
    u_short n2, i2;
    u_short n3, i3;
} VsFaceG4;

/* VS band 6: a model part's face list as model_fixup_face_indices walks it (the
 * part headers are 40 bytes, as MeshHeader): the list's offset from the
 * parts and its record count. */
typedef struct {
    u8 unk0[0x10];
    u_long faces;        /* 0x10 */
    u_long n_faces;      /* 0x14 */
    u8 unk18[0x10];
} VsModelPart;

KF_RETAIL_LAYOUT(VsModelPartSize, sizeof(VsModelPart) == 0x28);

/* The tag word before each face record: the record's length in words
 * and its GPU code. */
typedef struct {
    u_long unk0 : 8;
    u_long len : 8;
    u_long unk2 : 8;     /* byte 2 */
    u_long code : 8;
} VsFaceTag;

/* src/versus/model/mesh.c */
void mesh_draw_ft3_nccs(int count, MeshFaceFT3 *face, u_long *ot);
void mesh_draw_ft4_nccs(int count, MeshFaceFT4 *face, u_long *ot);
void mesh_draw_gt3_nccs(int count, MeshFaceGT3 *face, u_long *ot);
void mesh_draw_gt4_nccs(int count, MeshFaceGT4 *face, u_long *ot);
void mesh_draw_f3(int count, VsFaceF3 *face, u_long *ot);
void mesh_draw_f4(int count, VsFaceF4 *face, u_long *ot);
void mesh_draw_g3(int count, VsFaceG3 *face, u_long *ot);
void mesh_draw_g4(int count, VsFaceG4 *face, u_long *ot);
void mesh_draw_ft3(int count, MeshFaceFT3 *face, u_long *ot);
void mesh_draw_ft4(int count, MeshFaceFT4 *face, u_long *ot);
void mesh_draw_gt3(int count, MeshFaceGT3 *face, u_long *ot);
void mesh_draw_gt4(int count, MeshFaceGT4 *face, u_long *ot);
void mesh_draw_f3_nccs(int count, VsFaceF3 *face, u_long *ot);
void mesh_draw_f4_nccs(int count, VsFaceF4 *face, u_long *ot);
void mesh_draw_g3_nccs(int count, VsFaceG3 *face, u_long *ot);
void mesh_draw_g4_nccs(int count, VsFaceG4 *face, u_long *ot);
void mesh_draw_part_nccs(int part_arg);

/* src/versus/model/mesh_clip.c (mesh_nclip_triangle shares ST.EXE's declaration,
 * game/model/mesh.h) */
u_char *mesh_vertex_at(u16 offset);

/* src/versus/model/model_mirror.c */
void model_draw_mirrored(void);

#endif
