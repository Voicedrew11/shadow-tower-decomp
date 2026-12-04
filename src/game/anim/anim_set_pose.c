/*
 * Posing skeletal models: anim_set_pose runs a clip's node blocks up to a
 * frame and composes the node matrices, anim_prepare_any prepares a model
 * of either kind, anim_set_node_vertex reads a posed node's vertex. Retail
 * links them after the shared record and list composition (anim_compose.c).
 * ST.EXE object st.anim_set_pose.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <kf/lib/abi.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <INLINE_C.H>
#include <game/core/memory.h>
#include <game/gfx/gfx.h>
#include <game/model/mesh.h>
#include <game/core/scratch.h>
#include <game/anim/anim.h>
#include <game/anim/anim_local.h>

/*
 * Poses skeletal model `id` at `frame` (4096ths of the clip) of `clip`
 * through the slot at *setp (claiming one first): runs the clip's blocks
 * up to the frame (from the start again when going back) and composes the
 * node matrices. Returns 0 when no slot or node buffer is available.
 */
ADDRESS(0x8003569c, 0x40c)
int anim_set_pose(StAnimSet **setp, int id, int clip, u_long frame) {
    StAnimFile *file = world_state.model_files[id];
    StAnimSet *set = *setp;
    /* Per node: a list node, a record, a sub-record and a 12-byte list
     * (one would do; the buffer holds one per node). */
    u_long size = sizeof(StAnimNode) + sizeof(StAnimRecord) + sizeof(StAnimSubRecord) +
                  sizeof(StAnimList);
    u_long *data;
    u_long t;

    if (set == NULL) {
        anim_set_alloc(&set);
        if (set == NULL) {
            return 0;
        }

claim:
        set->model_id = id;
        set->owner = setp;
        if (set->nodes != NULL) {
            mem_free(set->nodes);
            set->nodes = NULL;
        }

        set->nodes = (StAnimNode *)mem_alloc(file->node_count * size);
        set->records = (StAnimRecord *)(set->nodes + file->node_count);
        set->sub_records = (StAnimSubRecord *)(set->records + file->node_count);
        set->list = (StAnimList *)(set->sub_records + file->node_count);
        if (set->nodes == NULL) {
            anim_slots_free_idle();
            anim_sets_free_idle();
            anim_slots_free_all();
            anim_sets_free_all();
            set->owner = NULL;
            set->model_id = 0xffff;

            return 0;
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
        while (set->blocks_run--) {
            set->next_block = (StAnimBlock *)((u_long *)set->next_block + set->next_block->length);
        }

        set->length = set->next_block->frame;
        set->next_block = set->first_block;
        set->blocks_run = 0;
        set->posed_frame = -1;
    }

    t = (set->length * frame) >> 12;
    set->clip = clip;
    if (t < set->posed_frame && set->posed_frame != (u_long)-1) {
        while (set->blocks_run++ < set->block_count) {
            set->next_block = anim_block_run(set->next_block->frame, set->next_block, set->list,
                    set->node_ids, set->node_table, (u_long *)(ANIM_MODEL(file) + 4));
        }

        set->blocks_run = 0;
        set->next_block = set->first_block;
    }

    SCRATCHPAD->anims = set->list;
    while (t >= set->next_block->frame) {
        set->next_block = anim_block_run(t, set->next_block, set->list, set->node_ids,
                set->node_table, (u_long *)(ANIM_MODEL(file) + 4));
        anim_list_compose();
        set->blocks_run++;
    }

    set->posed_frame = t;
    set->state = 10;

    return KF_PTR_RESULT(set);
}

/*
 * Prepares model `id` for drawing like anim_prepare, but frees the slot at
 * *slotp as both kinds for a model without animation and poses skeletal
 * models through anim_set_pose.
 */
ADDRESS(0x80035aa8, 0xd8)
int anim_prepare_any(StAnimState *slotp, int id, int clip, int frame) {
    ScratchPad *sp = SCRATCHPAD;
    StAnimState slot = *slotp;
    StAnimFile *file;
    u8 *model;

    if (world_state.model_files[id]->animated == 0) {
        if (slot.slot != NULL) {
            anim_set_free(slot.set);
            anim_slot_free(slot.slot);
        }

        file = world_state.model_files[id];
        model = ANIM_MODEL(file);
        sp->model = model;
        sp->header = MODEL_PARTS(model);
        sp->local_vertices = model + (MODEL_PARTS(model)->vertices + MODEL_HEADER_SIZE);

        return 1;
    }

    if (world_state.model_files[id]->node_count == 0) {
        return anim_pose(&slotp->slot, id, clip, frame);
    }

    return anim_set_pose(&slotp->set, id, clip, frame);
}

/*
 * The position of vertex `index` of part `node` of model `id`, moved by
 * that node's composed matrix in the slot `set`; a zero vector when the
 * model or slot is missing.
 */
ADDRESS(0x80035b80, 0x148)
void anim_set_node_vertex(StAnimSet *set, int id, int node, int index, VECTOR *out) {
    MATRIX unused;
    StAnimFile *file = world_state.model_files[id];
    StAnimNode *n;
    StAnimRecord *rec;
    SVECTOR *v;

    if (file == NULL || set == NULL) {
        out->vz = 0;
        out->vy = 0;
        out->vx = 0;

        return;
    }

    v = &PART_VERTICES(ANIM_MODEL(file), node)[index];
    n = anim_list_find_id(set->list, node);
    if (n == NULL) {
        return;
    }

    for (rec = n->record; rec != NULL; rec = rec->parent) {
        rec->composed = 0;
    }

    *SCRATCH_MATRIX(SCRATCHPAD) = identity_matrix;
    anim_record_compose(n->record);
    gte_ldv0(v);
    gte_rt();
    gte_stlvnl(out);
}
