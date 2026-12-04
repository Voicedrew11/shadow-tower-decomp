/*
 * VS.EXE animation and model-set functions of its own (src/versus/anim/); the
 * routines it shares with ST.EXE are declared in game/anim/anim.h.
 */
#ifndef VS_ANIM_H
#define VS_ANIM_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/gfx/gfx.h>

/* src/versus/anim/anim_node_vertex.c */
void anim_set_node_vertex(int id, int node, int index, VECTOR *out);

/* src/versus/anim/anim_set.c */
void model_fixup_face_indices(Model *model);
void *mem_alloc_main_ram(u32 size);           /* ST mem_alloc_checked */

/* src/versus/anim/anim_set_alloc.c */
void debug_print_matrix(MATRIX *m);

/* src/versus/anim/skip_list.c */
short *skip_list_entry(short *list, int index);

#endif
