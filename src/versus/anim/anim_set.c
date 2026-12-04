/*
 * Model files and skeletal animation: the loaded model's primitive fix-up,
 * the animated model registry, the animation slots and the main RAM
 * allocator. The first source of VS.EXE object vs.anim_set, which also
 * holds the shared node lists (anim_list_init.c, anim_list.c), the slot
 * claim (anim_set_alloc.c), record and list composition (anim_compose.c),
 * the pose (anim_set_pose.c), the fighter's model draw
 * (versus/fighter/fighter_draw_skeletal.c), the node list lookup
 * (anim_list_find_id.c) and the node vertex (anim_node_vertex.c), in that
 * order (config/units.toml).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <kf/lib/memory_layout.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/model/mesh.h>
#include <versus/model/mesh.h>
#include <kf/lib/null.h>
#include <MALLOC.H>
#include <game/core/memory.h>
#include <game/gfx/gfx.h>
#include <game/core/scratch.h>
#include <game/anim/anim.h>
#include <versus/core/data.h>
#include <INLINE_C.H>
#include <versus/core/scratch.h>
#include <GTEMAC.H>
#include <versus/core/buffer.h>
#include <versus/anim/anim.h>
#include <game/anim/anim_local.h>

/* The object's constants, then its switch tables. */
RODATA(0x800112a8, 0x134)
/* The renderers' default NCCS colour (128, 128, 128). */
SDATA(0x800632d0, 0x4)

/*
 * A loaded mesh model's primitive fix-up (its part count at +8): every
 * part's tagged face records get their vertex and normal indices turned
 * into byte offsets (8 bytes an entry).
 */

/*
 * Walks each part's face list: a tag word (GPU code in the top byte, the
 * record's length in words in the second) before each record. The code's
 * semi-transparency bit is ignored for the switch.
 */
ADDRESS(0x8002345c, 0x308)
void model_fixup_face_indices(Model *model)
{
    VsModelPart *part = (VsModelPart *)((u8 *)model + MODEL_HEADER_SIZE);
    int n = model->parts_count;
    int count;
    u32 *p;
    VsFaceTag tag;

    while (n--) {
        p = (u32 *)((u8 *)model + (part->faces + MODEL_HEADER_SIZE));
        count = part->n_faces;
        while (count--) {
            tag = *(VsFaceTag *)p++;
            tag.code &= ~2;
            tag.code |= 2;
            switch (tag.code & ~2) {
            case 0x24: {
                MeshFaceFT3 *f = (MeshFaceFT3 *)p;

                f->i0 <<= 3;
                f->i1 <<= 3;
                f->i2 <<= 3;
                f->normal <<= 3;
                break;
            }
            case 0x2c: {
                MeshFaceFT4 *f = (MeshFaceFT4 *)p;

                f->i0 <<= 3;
                f->i1 <<= 3;
                f->i2 <<= 3;
                f->i3 <<= 3;
                f->normal <<= 3;
                break;
            }
            case 0x34: {
                MeshFaceGT3 *f = (MeshFaceGT3 *)p;

                f->i0 <<= 3;
                f->i1 <<= 3;
                f->i2 <<= 3;
                f->n0 <<= 3;
                f->n1 <<= 3;
                f->n2 <<= 3;
                break;
            }
            case 0x3c: {
                MeshFaceGT4 *f = (MeshFaceGT4 *)p;

                f->i0 <<= 3;
                f->i1 <<= 3;
                f->i2 <<= 3;
                f->i3 <<= 3;
                f->n0 <<= 3;
                f->n1 <<= 3;
                f->n2 <<= 3;
                f->n3 <<= 3;
                break;
            }
            case 0x20: {
                VsFaceF3 *f = (VsFaceF3 *)p;

                f->i0 <<= 3;
                f->i1 <<= 3;
                f->i2 <<= 3;
                f->normal <<= 3;
                break;
            }
            case 0x28: {
                VsFaceF4 *f = (VsFaceF4 *)p;

                f->i0 <<= 3;
                f->i1 <<= 3;
                f->i2 <<= 3;
                f->i3 <<= 3;
                f->normal <<= 3;
                break;
            }
            case 0x30: {
                VsFaceG3 *f = (VsFaceG3 *)p;

                f->i0 <<= 3;
                f->i1 <<= 3;
                f->i2 <<= 3;
                f->n0 <<= 3;
                f->n1 <<= 3;
                f->n2 <<= 3;
                break;
            }
            case 0x38: {
                VsFaceG4 *f = (VsFaceG4 *)p;

                f->i0 <<= 3;
                f->i1 <<= 3;
                f->i2 <<= 3;
                f->i3 <<= 3;
                f->n0 <<= 3;
                f->n1 <<= 3;
                f->n2 <<= 3;
                f->n3 <<= 3;
                break;
            }
            }
            p += tag.len;
        }
        part++;
    }
}

/*
 * Registering an animated model file by id, the 12 skeletal
 * animation slots (initialise, retire, free), a malloc wrapper and the
 * animation node lists: initialisation, key lookup, insertion, removal,
 * the node command interpreter and the block runner. The
 * list functions are ST.EXE's (src/game/anim/anim_list*.c, shared with
 * ST.EXE); the rest are VS's copies of ST.EXE's src/game/anim/anim.c
 * and anim_set.c functions. VS keeps anim_list_find_id further on in this
 * file.
 */

/* VS's first copy of anim_register; the second is anim_register
 * (src/versus/anim/anim_slots.c). */
ADDRESS(0x80023764, 0x3c)
void anim_set_register(u16 id, StAnimFile *file)
{
    vs_gfx_state.model_files[id] = file;
    SCRATCHPAD->model = ANIM_MODEL(file);
}

ADDRESS(0x800237a0, 0x44)
void anim_sets_init(void)
{
    StAnimSet *set = vs_gfx_state.anim_sets;
    u16 i;

    i = 12;
    do {
        set->state = 0;
        set->nodes = NULL;
        set->records = NULL;
        set->sub_records = NULL;
        set->list = NULL;
        set++;
    } while (--i);
}

/* Puts every used slot in state 1. */
ADDRESS(0x800237e4, 0x3c)
void anim_sets_retire(void)
{
    StAnimSet *set = vs_gfx_state.anim_sets;
    u16 i;

    i = 12;
    do {
        if (set->state)
            set->state = 1;
        set++;
    } while (--i);
}

/* Frees a slot: clears its state and its owner's pointer and frees its four
 * buffers (ST.EXE's anim_set_free frees one node buffer). */
ADDRESS(0x80023820, 0xa0)
void anim_set_free(StAnimSet *set)
{
    set->state = 0;
    *set->owner = NULL;
    if (set->nodes != NULL) {
        free(set->nodes);
        set->nodes = NULL;
    }
    if (set->records != NULL) {
        free(set->records);
        set->records = NULL;
    }
    if (set->sub_records != NULL) {
        free(set->sub_records);
        set->sub_records = NULL;
    }
    if (set->list != NULL) {
        free(set->list);
        set->list = NULL;
    }
}

/* Frees every slot in state 1. */
ADDRESS(0x800238c0, 0x6c)
void anim_sets_free_idle(void)
{
    StAnimSet *set = vs_gfx_state.anim_sets;
    u16 i;

    i = 12;
    do {
        if (set->state == 1)
            anim_set_free(set);
        set++;
    } while (--i);
}

/* Frees every slot in use. */
ADDRESS(0x8002392c, 0x60)
void anim_sets_free_all(void)
{
    StAnimSet *set = vs_gfx_state.anim_sets;
    s16 i;

    i = 12;
    do {
        if (set->state)
            anim_set_free(set);
        set++;
    } while (--i);
}

/* The C library's malloc, or NULL when the result is not in main RAM: a
 * second copy of mem_alloc_checked (src/versus/core/memory.c). */
ADDRESS(0x8002398c, 0x44)
void *mem_alloc_main_ram(u32 size)
{
    u8 *p = (u8 *)malloc(size);

    if ((u32)(p - (u8 *)KF_KSEG0_BASE) > KF_MAIN_RAM_BYTES - 1)
        return NULL;
    return p;
}
