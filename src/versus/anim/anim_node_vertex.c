/*
 * A fighter's posed node vertex. Part of VS.EXE object vs.anim_set, after
 * the shared node list lookup (src/game/anim/anim_list_find_id.c).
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
 * The position of vertex `index` of part `node` of fighter `id`'s model,
 * moved by that node's composed matrix in the fighter's skeletal slot; a
 * zero vector when the model or slot is missing (ST.EXE's
 * anim_set_node_vertex composes from identity_matrix, VS from a local
 * identity).
 */
ADDRESS(0x800256bc, 0x1bc)
void anim_set_node_vertex(int id, int node, int index, VECTOR *out)
{
    MATRIX unused;
    StAnimSet *set = shared_buffer.fighter[id].anim_set;
    StAnimFile *file = (StAnimFile *)shared_buffer.fighter[id].file;
    MATRIX identity = {{{4096, 0, 0}, {0, 4096, 0}, {0, 0, 4096}}};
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
    if (n == NULL)
        return;
    for (rec = n->record; rec != NULL; rec = rec->parent)
        rec->composed = 0;
    *SCRATCH_MATRIX(SCRATCHPAD) = identity;
    anim_record_compose(n->record);
    gte_ldv0(v);
    gte_rt();
    gte_stlvnl(out);
}
