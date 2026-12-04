/*
 * Posing a skeletal model: ST.EXE's anim_prepare_any and anim_set_pose in
 * one. Part of VS.EXE object vs.anim_set, after the shared record and list
 * composition (src/game/anim/anim_compose.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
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
#include <versus/core/funcs.h>
#include <INLINE_C.H>
#include <versus/core/scratch.h>
#include <GTEMAC.H>
#include <versus/core/buffer.h>
#include <game/anim/anim_local.h>

/*
 * ST.EXE's anim_prepare_any and anim_set_pose in one: for a model without
 * animation frees the slot at *setp and points the scratchpad at the model
 * (returns 1); otherwise poses skeletal model `id` at `frame` (4096ths of
 * the clip) of `clip` through the slot at *setp, claiming one and its four
 * buffers first (freeing every slot until the buffers fit). Returns the
 * slot, or 0 when none is free.
 */
ADDRESS(0x800246d8, 0x484)
int anim_set_pose(StAnimSet **setp, int id, int clip, u_long frame)
{
    StAnimFile *file = vs_gfx_state.model_files[id];
    StAnimSet *set = *setp;
    VsScratchPad *sp = VS_SCRATCHPAD;
    StAnimFile *still;
    u_long t;
    u_long *data;
    u8 *model;

    if (file->animated == 0) {
        if (set != NULL)
            anim_set_free(set);
        still = vs_gfx_state.model_files[id];
        model = ANIM_MODEL(still);
        sp->model = model;
        sp->header = MODEL_PARTS(model);
        sp->local_vertices = model + (MODEL_PARTS(model)->vertices + 12);
        return 1;
    }
    if (set == NULL) {
        anim_set_alloc(&set);
        if (set == NULL)
            return 0;
    claim:
        set->model_id = id;
        set->owner = setp;
    retry:
        set->nodes = (StAnimNode *)mem_alloc_main_ram(file->node_count * sizeof(StAnimNode));
        set->records = (StAnimRecord *)mem_alloc_main_ram(file->node_count * sizeof(StAnimRecord));
        set->sub_records =
            (StAnimSubRecord *)mem_alloc_main_ram(file->node_count * sizeof(StAnimSubRecord));
        set->list = (StAnimList *)mem_alloc_main_ram(file->node_count * sizeof(StAnimList));
        if (set->nodes == NULL || set->records == NULL || set->sub_records == NULL ||
            set->list == NULL) {
            anim_sets_free_all();
            goto retry;
        }
        *setp = set;
        anim_list_init(set, file->node_count);
        set->node_ids = (u_long *)((u8 *)file + file->frames);
        set->node_table = (u8 *)file + file->clips;
    } else if (set->model_id != id) {
        anim_set_free(set);
        set->clip = 255;
        goto claim;
    }
    if (set->clip != clip) {
        data = (u_long *)((u8 *)file + ((u_long *)((u8 *)file + file->skeletal_clips))[clip]);
        set->first_block = (StAnimBlock *)(data + 1);
        set->block_count = *(u_long *)set->first_block;
        set->first_block = (StAnimBlock *)(data + 2);
        set->next_block = set->first_block;
        set->blocks_run = set->block_count - 1;
        while (set->blocks_run--)
            set->next_block = (StAnimBlock *)((u_long *)set->next_block + set->next_block->length);
        set->length = set->next_block->frame;
        set->next_block = set->first_block;
        set->blocks_run = 0;
        set->posed_frame = -1;
    }
    t = (set->length * frame) >> 12;
    set->clip = clip;
    if (t < set->posed_frame && set->posed_frame != (u_long)-1) {
        while (set->blocks_run++ < set->block_count) {
            set->next_block = anim_block_run(set->next_block->frame, set->next_block, set->list, set->node_ids,
                                        set->node_table, (u_long *)(ANIM_MODEL(file) + 4));
        }
        set->blocks_run = 0;
        set->next_block = set->first_block;
    }
    sp->anims = set->list;
    if (set->posed_frame != t) {
        while (t >= set->next_block->frame) {
            set->next_block = anim_block_run(t, set->next_block, set->list, set->node_ids, set->node_table,
                                        (u_long *)(ANIM_MODEL(file) + 4));
            anim_list_compose();
            set->blocks_run++;
        }
    }
    set->posed_frame = t;
    set->state = 2;
    return (int)set;
}
