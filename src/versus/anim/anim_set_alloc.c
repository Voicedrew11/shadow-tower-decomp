/*
 * Claiming an animation slot and a debug matrix print.
 * Part of VS.EXE object vs.anim_set, after the shared node lists.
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

/* Finds a free slot, or NULL (ST.EXE's anim_set_alloc frees the state-1
 * slots and searches again; VS gives up). */
ADDRESS(0x800241b4, 0x58)
void anim_set_alloc(StAnimSet **out)
{
    u16 i;

    *out = vs_gfx_state.anim_sets;
    i = 12;
    do {
        if (!(*out)->state) {
            (*out)->clip = 255;
            return;
        }
        (*out)++;
    } while (--i);
    *out = NULL;
}

/* Debug print of a matrix (unused). */
ADDRESS(0x8002420c, 0x90)
void debug_print_matrix(MATRIX *m)
{
    FntPrint("==== Matrixprint ====\n");
    FntPrint("%5d %5d %5d\n", m->m[0][0], m->m[0][1], m->m[0][2]);
    FntPrint("%5d %5d %5d\n", m->m[1][0], m->m[1][1], m->m[1][2]);
    FntPrint("%5d %5d %5d\n", m->m[2][0], m->m[2][1], m->m[2][2]);
    FntPrint("%5d %5d %5d\n", m->t[0], m->t[1], m->t[2]);
}
