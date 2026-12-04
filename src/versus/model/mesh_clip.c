/*
 * VS.EXE: scratchpad vertex access and the three-point NCLIP (WIP module).
 * VS's copies of ST.EXE's mesh_vertex_at and mesh_nclip_triangle (src/game/model/mesh.c).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <INLINE_C.H>
#include <versus/core/scratch.h>
#include <versus/model/mesh.h>

/* The scratchpad vertex buffer at byte offset `offset` (a face's i0..i3);
 * nothing in VS.EXE calls it (ST.EXE's copy is uncalled too). */
ADDRESS(0x80025878, 0x14)
u_char *mesh_vertex_at(u16 offset)
{
    return VS_SCRATCHPAD->vertices + offset;
}

/* Loads three screen points from the scratchpad buffer and stores NCLIP. */
ADDRESS(0x8002588c, 0x64)
void mesh_nclip_triangle(u16 i0, u16 i1, u16 i2)
{
    VsScratchPad *sp = VS_SCRATCHPAD;
    u_char *base = sp->vertices;

    sp->sxy0 = (u_long *)(base + i0);
    sp->sxy1 = (u_long *)(base + i1);
    sp->sxy2 = (u_long *)(base + i2);
    gte_ldsxy3(*sp->sxy0, *sp->sxy1, *sp->sxy2);
    gte_nclip();
    gte_stopz(&VS_SCRATCHPAD->opz);
}
