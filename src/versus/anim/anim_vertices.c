/*
 * VS.EXE: the per-vertex difference, VS's copy of ST.EXE's vertices_sub
 * (src/game/anim/anim.c). VS.EXE object vs.anim_vertices; the shared sum
 * and list copy (src/game/anim/vertices.c, vertex_list.c) and the indexed
 * list lookup (skip_list.c) follow as objects of their own.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/core/memory.h>
#include <game/core/scratch.h>
#include <game/anim/anim.h>
#include <versus/core/data.h>
#include <versus/core/funcs.h>

/* dst = to - from, per vertex. */
ADDRESS(0x80027c64, 0x7c)
void vertices_sub(SVECTOR *dst, SVECTOR *from, SVECTOR *to, int count)
{
    while (count--) {
        dst->vx = to->vx - from->vx;
        dst->vy = to->vy - from->vy;
        dst->vz = to->vz - from->vz;
        dst++;
        to++;
        from++;
    }
}
