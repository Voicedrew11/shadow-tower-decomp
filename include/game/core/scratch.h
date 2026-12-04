/*
 * The scratchpad (fixed data cache at 0x1f800000) as ST.EXE's game code
 * uses it. Every access is an absolute `lui 0x1f80` base with no
 * relocation, so the sources spell the fixed address. The mesh renderers,
 * the visible-set culling and the src/game/model/mesh.c GTE helpers use disjoint words;
 * only those are named, the rest stay opaque.
 */
#ifndef ST_SCRATCH_H
#define ST_SCRATCH_H

#include <kf/lib/types.h>
#include <kf/lib/memory_layout.h>
#include <kf/lib/offsetof.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/gfx/gfx.h>
#include <game/model/mesh.h>

/* A word counter in the mesh phase, or two halfword parameters in the
 * world phase (240 at 0x90 and 320 at 0x92). */
typedef union {
    int count;
    short halves[2];
} ScratchPrimitiveCount;

KF_LAYOUT(ScratchPrimitiveCountSize, sizeof(ScratchPrimitiveCount) == 4);
KF_LAYOUT(ScratchPrimitiveCountWordWidth, sizeof(((ScratchPrimitiveCount *)0)->count) == 4);
KF_LAYOUT(ScratchPrimitiveCountHalvesWidth, sizeof(((ScratchPrimitiveCount *)0)->halves) == 4);
KF_LAYOUT(ScratchPrimitiveCountWordAt0, offsetof(ScratchPrimitiveCount, count) == 0);
KF_LAYOUT(ScratchPrimitiveCountHalvesAt0, offsetof(ScratchPrimitiveCount, halves) == 0);

typedef struct {
    u_long *ot;          /* 0x00 */
    int far_z;           /* 0x04: faces at or beyond this OT depth are culled */
    u8 unk8[4];          /* 0x08 */
    u8 *model;           /* 0x0c */
    u_long *prim;        /* 0x10: next free primitive word */
    u_long *prim_end;    /* 0x14: end of the primitive buffer */
    u8 unk18[4];         /* 0x18 */
    u8 *faces;           /* 0x1c: face cursor the renderers hand back */
    MeshHeader *header;  /* 0x20 */
    u8 *normals;         /* 0x24 */
    u8 unk28[4];         /* 0x28 */
    /* 0x2c: one word, two phases: mesh_nclip_triangle's first screen-point
     * pointer, and the near-face renderers' saved RGB (gte_strgb/gte_ldrgb) */
    union {
        u_long *ptr;
        CVECTOR rgb;
    } nclip_v0;
    u_long *nclip_v1;    /* 0x30: mesh_nclip_triangle's second screen-point pointer */
    u_long *vertex_out;  /* 0x34 */
    u_long *part_vertex_start; /* 0x38: world_project_parts' output start for the current part */
    u8 *part_vertices;   /* 0x3c: the world renderers' model-space vertices (SVECTOR) */
    u8 *vertices;        /* 0x40: transformed vertices (MeshVertex), by byte offset */
    CVECTOR part_rgb;    /* 0x44: the world renderers' NCCS input colour; .cd carries the GPU code */
    u8 *local_vertices;  /* 0x48: SVECTOR model-space vertices, same indices */
    u8 unk4C[4];         /* 0x4c */
    long vertex_pos;     /* 0x50: model_draw's camera-space vertex (a VECTOR over 0x50..0x5c) */
    long unk54;          /* 0x54 */
    long flag;           /* 0x58: GTE FLAG after world_transform_parts' RTV0TR */
    u8 unk5C[4];         /* 0x5c */
    CVECTOR rgb;         /* 0x60: NCDS input colour; .cd carries the GPU code */
    s32 depth_cue_near;  /* 0x64: copied from the lighting's +0x68 */
    s32 depth_cue_far;   /* 0x68: copied from the lighting's +0x6a */
    u8 unk6C[4];         /* 0x6c */
    long opz;            /* 0x70: NCLIP result */
    long opz2;           /* 0x74: NCLIP of a quad's second triangle */
    u8 unk78[8];         /* 0x78 */
    int near_z;          /* 0x80: faces at or before this OT depth are culled */
    int z_max;           /* 0x84: the world renderers' farthest vertex depth of a face */
    int z_ot;            /* 0x88: its OT depth */
    int face_count;      /* 0x8c: faces submitted */
    ScratchPrimitiveCount prim_count; /* 0x90..0x93: phase word/halfword views */
    s32 prim_alloc_count; /* 0x94: the model renderers' fourth per-frame counter (world_state.prim_alloc_count) */
    u_short clut_base;   /* 0x98: added to subdivided faces' CLUT */
    u8 unk9A[2];         /* 0x9a */
    SVECTOR node_trans;  /* 0x9c: a node translation anim_record_compose transforms */
    struct StAnimList *anims; /* 0xa4: the node list anim_list_compose composes and model_draw_list draws */
    VECTOR part_pos;     /* 0xa8: a record's camera-space position (RTV0TR result);
                          * model_draw and the anim sets use 0xa8..0xc8 as a MATRIX
                          * (SCRATCH_MATRIX) */
    u8 unkB8[4];         /* 0xb8 */
    long model_t[3];     /* 0xbc: st.model_draw's model translation (the MATRIX's t) */
    u8 vram_tags[16];    /* 0xc8: block tag per slot (low four bits) */
    SVECTOR model_rot;   /* 0xd8: rotation world_draw_creatures hands model_draw */
    s32 point_x;         /* 0xe0: a position view_point_in_near_cone tests (x, y, z) */
    s32 point_y;         /* 0xe4 */
    s32 point_z;         /* 0xe8 */
    u8 unkEC[4];         /* 0xec */
    u8 *model_needed_cur; /* 0xf0: cursor into model_needed */
    u32 *unkF4;          /* 0xf4: &unk244 */
    u8 model_needed[40]; /* 0xf8: slot flag bytes cleared per frame (up to 332, over the
                          * following fields: the object passes run in another phase) */
    SVECTOR part_offset; /* 0x120: a record's viewer-relative position, scaled to 16 bits */
    long x;              /* 0x128: the position vis_measure_position measures */
    long y;              /* 0x12c */
    long z;              /* 0x130 */
    u8 unk134[0x50];     /* 0x134 */
    s32 faces_left;      /* 0x184: the Gouraud world renderers' face countdown */
    u8 unk188[0x28];     /* 0x188 */
    s32 part_vertex_count; /* 0x1b0..0x1e0: per-frame counters world_draw saves back to world_state; this one counts vertices projected */
    s32 part_faces;      /* 0x1b4: faces the world renderers submitted */
    s32 saved_prim_count; /* 0x1b8: world_state.prim_count, kept here by world_draw across the world renderers */
    s32 part_prims;      /* 0x1bc: primitives they emitted undivided */
    s32 part_div_prims;  /* 0x1c0: primitives RCpoly* emitted (4^ndiv each) */
    s32 unk1C4;          /* 0x1c4 */
    s32 unk1C8;          /* 0x1c8 */
    s32 unk1CC;          /* 0x1cc */
    s32 unk1D0;          /* 0x1d0 */
    s32 unk1D4;          /* 0x1d4 */
    s32 unk1D8;          /* 0x1d8 */
    s32 unk1DC;          /* 0x1dc */
    s32 unk1E0;          /* 0x1e0 */
    s32 turn;            /* 0x1e4: the current block's quarter turn (MapBlock.turn bits 0-1) */
    u8 no_plane_test;    /* 0x1e8 */
    u8 unk1E9;           /* 0x1e9 */
    short offset_x;      /* 0x1ea */
    short offset_y;      /* 0x1ec */
    short offset_z;      /* 0x1ee */
    long plane[6];       /* 0x1f0 */
    long pitch_sin;      /* 0x208 */
    s32 part_shift;      /* 0x20c: halvings part_offset needed to fit 16 bits */
    u8 unk210[0x34];     /* 0x210 */
    u32 unk244[38];    /* 0x244: object passes clear 4..75 words (another phase) */
    u8 unk2DC[0xb8];     /* 0x2dc: the menu screens' fields in their phase
                          * (MenuScratch, game/menu/menu.h) */
    StLight *model_light; /* 0x394: lighting environment lighting_load_gte blends toward */
    u8 unk398[0x2c];     /* 0x398 */
    StLight *light;      /* 0x3c4: the world renderers' lighting environment */
} ScratchPad;

KF_RETAIL_LAYOUT(ScratchPrimitiveCountAt0x90, offsetof(ScratchPad, prim_count) == 0x90);
KF_RETAIL_LAYOUT(ScratchPrimitiveCountEndsAt0x94, offsetof(ScratchPad, prim_alloc_count) == 0x94);
KF_RETAIL_LAYOUT(ScratchPadAnimsAt0xA4, offsetof(ScratchPad, anims) == 0xa4);

#define SCRATCHPAD ((ScratchPad *)KF_SCRATCHPAD_ADDR)
/* The MATRIX model_draw and the anim sets build at 0xa8..0xc8. */
#define SCRATCH_MATRIX(sp) ((MATRIX *)&(sp)->part_pos)

#endif
