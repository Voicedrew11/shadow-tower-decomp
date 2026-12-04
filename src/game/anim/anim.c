/*
 * Animation files: registering a pack of model files and one file, and the
 * per-vertex difference (vertices_sub). ST.EXE object st.anim, the first of
 * the animation run that follows the renderer (vertices.c, vertex_list.c,
 * vertex_list_scale.c, anim_find_key.c, anim_slots.c and the node lists
 * follow, each an object of its own).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <game/core/memory.h>
#include <game/core/scratch.h>
#include <game/anim/anim.h>
#include <game/world/vis.h>
#include <game/model/model_load.h>
#include <game/menu/menu.h>
#include <game/anim/anim_local.h>

/*
 * Registers the files of a pack (a count, then the files back to back)
 * under consecutive ids from `id`; files of 4 bytes or less are skipped.
 */
ADDRESS(0x800339c4, 0x84)
void anim_register_pack(u16 id, u8 *pack) {
    ScratchPad *sp = SCRATCHPAD;
    u16 count = *(u16 *)pack;
    StAnimFile *file;
    u_long size;

    pack += 4;
    while (count--) {
        file = (StAnimFile *)pack;
        size = file->size;
        if (size >= 5) {
            world_state.model_files[id] = file;
            sp->model = ANIM_MODEL(file);
        }

        pack += size;
        id++;
    }
}

ADDRESS(0x80033a48, 0x3c)
void anim_register(u16 id, StAnimFile *file) {
    world_state.model_files[id] = file;
    SCRATCHPAD->model = ANIM_MODEL(file);
}

/* dst = to - from, per vertex. */
ADDRESS(0x80033a84, 0x7c)
void vertices_sub(SVECTOR *dst, SVECTOR *from, SVECTOR *to, int count) {
    while (count--) {
        dst->vx = to->vx - from->vx;
        dst->vy = to->vy - from->vy;
        dst->vz = to->vz - from->vz;
        dst++;
        from++;
        to++;
    }
}
