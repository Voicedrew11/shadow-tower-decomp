/*
 * TIM images and fighter textures: uploading TIM runs shifted to other texture
 * pages or at given positions, offsetting a fighter model's texture pages and
 * setting its semi-transparency. Uses ANIM_MODEL and MODEL_PARTS from
 * <versus/core/main_local.h>.
 * Part of VS.EXE object vs.main (src/units/vs/main.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <psyq/libc.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <LIBCD.H>
#include <LIBSPU.H>
#include <LIBSND.H>
#include <LIBSN.H>
#include <game/model/mesh.h>
#include <game/anim/anim.h>
#include <versus/core/data.h>
#include <versus/core/buffer.h>
#include <versus/core/pad.h>
#include <versus/core/scratch.h>
#include <versus/sound/sound.h>
#include <versus/core/funcs.h>
#include <INLINE_C.H>
#include <versus/menu/menu.h>
#include <versus/core/main.h>
#include <psyq/kernel.h>
#include <LIBPAD.H>
#include <LIBMCRD.H>
#include <game/core/data.h>
#include <versus/core/main_local.h>

/* Uploads a run of TIM images, shifting each image `page` texture pages
 * right and each CLUT `clut_y` lines down. */
ADDRESS(0x80012b50, 0xdc)
void tim_load_images_shifted(u_long *data, int page, int clut_y)
{
    u_long *tim = data;
    u_long flags;
    u_long *p;
    u_long *clut;
    u_long *clut_data;
    u_long *image;
    u_long *image_data;

    for (;;) {
        p = tim;
        if (p[0] != 0x10)
            return;
        tim += 2;
        flags = p[1];
        if (flags & 8) {
            clut_data = p + 5;
            clut = tim;
            tim = (u_long *)((u_char *)tim + p[2]);
        }
        image = tim;
        image_data = image + 3;
        tim = (u_long *)((u_char *)tim + image[0]);
        if (flags & 8) {
            ((RECT *)(clut + 1))->y += clut_y;
            LoadImage((RECT *)(clut + 1), clut_data);
        }
        ((RECT *)(image + 1))->x += page * 64;
        LoadImage((RECT *)(image + 1), image_data);
    }
}

/* Uploads a run of TIM images to the given image and CLUT positions. */
ADDRESS(0x80012c2c, 0xe4)
void tim_load_images_at(u_long *data, DVECTOR *pos, DVECTOR *clut_pos)
{
    u_long *tim = data;
    u_long flags;
    u_long *p;
    u_long *clut;
    u_long *clut_data;
    u_long *image;
    u_long *image_data;

    for (;;) {
        p = tim;
        if (p[0] != 0x10)
            return;
        tim += 2;
        flags = p[1];
        if (flags & 8) {
            clut_data = p + 5;
            clut = tim;
            tim = (u_long *)((u_char *)tim + p[2]);
        }
        image = tim;
        image_data = image + 3;
        tim = (u_long *)((u_char *)tim + image[0]);
        if (flags & 8) {
            ((RECT *)(clut + 1))->x = clut_pos->vx;
            ((RECT *)(clut + 1))->y = clut_pos->vy;
            LoadImage((RECT *)(clut + 1), clut_data);
        }
        ((RECT *)(image + 1))->x = pos->vx;
        ((RECT *)(image + 1))->y = pos->vy;
        LoadImage((RECT *)(image + 1), image_data);
    }
}

/* Walks the faces of the current part (sp->header, from sp->faces) of one
 * primitive kind, applying `stmt` to each; face_of(type) is the face at
 * the cursor, reread through the scratchpad at each use. */
#define VS_PART_FACES(count, type, stmt)                                     \
    for (k = sp->header->count; k-- != 0; sp->faces += sizeof(type)) {      \
        stmt;                                                               \
    }
#define face_of(type) ((type *)sp->faces)

/* Applies `op` to every face of the current part, kind by kind. */
#define VS_PART_ALL_FACES(op)                                                \
    VS_PART_FACES(n_ft3, MeshFaceFT3, op(MeshFaceFT3));                      \
    VS_PART_FACES(n_ft4, MeshFaceFT4, op(MeshFaceFT4));                      \
    VS_PART_FACES(n_gt3, MeshFaceGT3, op(MeshFaceGT3));                      \
    VS_PART_FACES(n_gt4, MeshFaceGT4, op(MeshFaceGT4))

/* fighter_offset_textures's shift: texture page and CLUT line. */
#define VS_SHIFT_TEXTURE(type)                                               \
    MESH_WORD_HI(face_of(type)->uv1_tpage) += page;                          \
    MESH_WORD_HI(face_of(type)->uv0_clut) += clut_y << 6

/* fighter_set_semi_trans's semi-transparency mode (tpage bits 5-6). */
#define VS_SET_BLEND(type)                                                   \
    MESH_WORD_HI(face_of(type)->uv1_tpage) =                                 \
        (MESH_WORD_HI(face_of(type)->uv1_tpage) & ~0x60) | mode

/* Moves every face of fighter `id`'s model `id` * 4 texture pages right
 * and its CLUTs `id` * 12 lines down, then the second model's faces when
 * one is loaded. Kind 1 models walk every part of the model the caller
 * put in sp->model, kind 2 only its first. */
ADDRESS(0x80012d10, 0x65c)
void fighter_offset_textures(int id)
{
    VsScratchPad *sp = VS_SCRATCHPAD;
    int page = id * 4;
    int clut_y = id * 12;
    int n;
    int k;

    switch (shared_buffer.fighter[id].model_kind) {
    case 1:
        sp->header = MODEL_PARTS(sp->model);
        for (n = ((u_long *)sp->model)[2]; n-- != 0; sp->header++) {
            sp->faces = sp->model + (sp->header->faces + 12);
            VS_PART_ALL_FACES(VS_SHIFT_TEXTURE);
        }
        break;
    case 2:
        sp->header = MODEL_PARTS(sp->model);
        sp->faces = sp->model + (sp->header->faces + 12);
        VS_PART_ALL_FACES(VS_SHIFT_TEXTURE);
        break;
    }
    if (shared_buffer.fighter[id].effect_model[0] != 0) {
        sp->model = (u8 *)shared_buffer.fighter[id].effect_model;
        sp->header = MODEL_PARTS(sp->model);
        for (n = ((u_long *)sp->model)[2]; n-- != 0; sp->header++) {
            sp->faces = sp->model + (sp->header->faces + 12);
            VS_PART_ALL_FACES(VS_SHIFT_TEXTURE);
        }
    }
}

/* Sets the semi-transparency mode (tpage bits 5-6) of every face of
 * fighter `id`'s model to `mode`: every part for a kind 1 model, the
 * first for kind 2. */
ADDRESS(0x8001336c, 0x374)
void fighter_set_semi_trans(int id, int mode)
{
    VsScratchPad *sp = VS_SCRATCHPAD;
    StAnimFile *file = (StAnimFile *)shared_buffer.fighter[id].file;
    int n;
    int k;

    mode <<= 5;
    switch (shared_buffer.fighter[id].model_kind) {
    case 1:
        sp->model = ANIM_MODEL(file);
        sp->header = MODEL_PARTS(sp->model);
        for (n = ((u_long *)sp->model)[2]; n-- != 0; sp->header++) {
            sp->faces = sp->model + (sp->header->faces + 12);
            VS_PART_ALL_FACES(VS_SET_BLEND);
        }
        break;
    case 2:
        sp->model = ANIM_MODEL(file);
        sp->header = MODEL_PARTS(sp->model);
        sp->faces = sp->model + (sp->header->faces + 12);
        VS_PART_ALL_FACES(VS_SET_BLEND);
        break;
    }
}
