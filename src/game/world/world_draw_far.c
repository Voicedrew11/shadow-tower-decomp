/*
 * World block drawers, far pass (NCCS lighting, one drawer per face kind),
 * and world_draw, which sets up the scratchpad, builds and culls the visible
 * list, transforms the parts and runs the far and near passes. Uses
 * PART_VERTEX from <game/world/world_draw_local.h>.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/port_hook.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <INLINE_C.H>
#include <game/core/scratch.h>
#include <game/model/mesh.h>
#include <game/world/vis.h>
#include <RAND.H>
#include <game/world/world.h>
#include <game/world/world_draw_local.h>

ADDRESS(0x8001f954, 0x3ac)
void world_draw_ft3_far(VECTOR *trans) {
    ScratchPad *sp = SCRATCHPAD;
    MapBlock *rec;
    MeshFaceFT3 *face;
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    POLY_FT3 *p;
    int i;
    int n;
    int t;

    (void)trans;
    i = vis_lists.n_visible;
    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        if (rec->draw_flags & 3) {
            sp->header = MODEL_PARTS(sp->model) + rec->part;
            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        } else {
            sp->turn = rec->turn & 3;
            gte_SetLightMatrix(&sp->light->light[sp->turn]);
            sp->header = MODEL_PARTS(sp->model) + rec->part;
            sp->part_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
            sp->normals = sp->model + MODEL_HEADER_SIZE + sp->header->normals;
            face = (MeshFaceFT3 *)(sp->model + MODEL_HEADER_SIZE + sp->header->faces);
            n = sp->header->n_ft3;
            sp->part_faces += n;
            while ((t = n, n = n - 1, t)) {
                v0 = PART_VERTEX(sp, face->i0);
                v1 = PART_VERTEX(sp, face->i1);
                v2 = PART_VERTEX(sp, face->i2);
                gte_ldsxy3(*(u_long *)&v0->sxy, *(u_long *)&v1->sxy, *(u_long *)&v2->sxy);
                gte_nclip();
                sp->part_rgb.cd = face->code | 0x24;
                gte_stopz(&sp->opz);
                if (sp->opz <= 0) {
                    face++;
                    continue;
                }

                gte_stsxy3_ft3(sp->prim);
                sp->near_z = sp->z_max = v0->z;
                if (sp->z_max < v1->z) {
                    sp->z_max = v1->z;
                }

                if (v1->z < sp->near_z) {
                    sp->near_z = v1->z;
                }

                if (sp->z_max < v2->z) {
                    sp->z_max = v2->z;
                }

                if (v2->z < sp->near_z) {
                    sp->near_z = v2->z;
                }

                sp->z_ot = (sp->z_max >> 5) + face->depth_bias;
                if (sp->z_ot >= 4096 || sp->z_ot < sp->face_count) {
                    face++;
                    continue;
                }

                p = (POLY_FT3 *)sp->prim;
                if (sp->prim_end < (u_long *)(p + 1)) {
                    return;
                }

                sp->prim = (u_long *)(p + 1);
                sp->part_prims++;
                gte_ldv0(sp->normals + face->normal);
                gte_ldrgb(&sp->part_rgb);
                *(u_long *)&p->u0 = face->uv0_clut;
                *(u_long *)&p->u1 = face->uv1_tpage;
                gte_nccs_b();
                *(u_short *)&p->u2 = face->uv2;
                mesh_set_tag(sp->ot + sp->z_ot, p, 7);
                gte_strgb(&p->r0);
                mesh_set_ot(sp->ot + sp->z_ot, p);
                face++;
            }

            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        }
    }
}

ADDRESS(0x8001fd00, 0x464)
void world_draw_ft4_far(VECTOR *trans) {
    ScratchPad *sp = SCRATCHPAD;
    MapBlock *rec;
    MeshFaceFT4 *face;
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    MeshVertex *v3;
    POLY_FT4 *p;
    int i;
    int n;
    int t;

    (void)trans;
    i = vis_lists.n_visible;
    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        if (rec->draw_flags & 3) {
            sp->header = MODEL_PARTS(sp->model) + rec->part;
            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        } else {
            sp->turn = rec->turn & 3;
            gte_SetLightMatrix(&sp->light->light[sp->turn]);
            sp->header = MODEL_PARTS(sp->model) + rec->part;
            sp->part_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
            sp->normals = sp->model + MODEL_HEADER_SIZE + sp->header->normals;
            face = (MeshFaceFT4 *)(sp->model + MODEL_HEADER_SIZE + sp->header->faces);
            face = (MeshFaceFT4 *)((u8 *)face + sp->header->n_ft3 * sizeof(MeshFaceFT3));
            n = sp->header->n_ft4;
            sp->part_faces += n;
            while ((t = n, n = n - 1, t)) {
                v0 = PART_VERTEX(sp, face->i0);
                v1 = PART_VERTEX(sp, face->i1);
                v2 = PART_VERTEX(sp, face->i2);
                gte_ldsxy3(*(u_long *)&v0->sxy, *(u_long *)&v1->sxy, *(u_long *)&v2->sxy);
                gte_nclip();
                sp->part_rgb.cd = face->code | 0x2c;
                gte_stopz(&sp->opz);
                v3 = PART_VERTEX(sp, face->i3);
                gte_stsxy3_ft4(sp->prim);
                gte_ldsxy0(*(u_long *)&v3->sxy);
                gte_nclip();
                gte_stopz(&sp->opz2);
                if (sp->opz <= 0 && sp->opz2 >= 0) {
                    face++;
                    continue;
                }

                gte_stsxy0(&((POLY_FT4 *)sp->prim)->x3);
                sp->near_z = sp->z_max = v0->z;
                if (sp->z_max < v1->z) {
                    sp->z_max = v1->z;
                }

                if (v1->z < sp->near_z) {
                    sp->near_z = v1->z;
                }

                if (sp->z_max < v2->z) {
                    sp->z_max = v2->z;
                }

                if (v2->z < sp->near_z) {
                    sp->near_z = v2->z;
                }

                if (sp->z_max < v3->z) {
                    sp->z_max = v3->z;
                }

                if (v3->z < sp->near_z) {
                    sp->near_z = v3->z;
                }

                sp->z_ot = (sp->z_max >> 5) + face->depth_bias;
                if (sp->z_ot >= 4096 || sp->z_ot < sp->face_count) {
                    face++;
                    continue;
                }

                p = (POLY_FT4 *)sp->prim;
                if (sp->prim_end < (u_long *)(p + 1)) {
                    return;
                }

                sp->prim = (u_long *)(p + 1);
                sp->part_prims++;
                p->clut = MESH_WORD_HI(face->uv0_clut);
                p->tpage = MESH_WORD_HI(face->uv1_tpage);
                gte_ldv0(sp->normals + face->normal);
                gte_ldrgb(&sp->part_rgb);
                *(u_long *)&p->u0 = face->uv0_clut;
                *(u_long *)&p->u1 = face->uv1_tpage;
                gte_nccs_b();
                *(u_short *)&p->u2 = face->uv2;
                *(u_short *)&p->u3 = face->uv3;
                gte_strgb(&p->r0);
                face++;
                mesh_add_prim(sp->ot + sp->z_ot, p, 9);
            }

            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        }
    }
}

ADDRESS(0x80020164, 0x424)
void world_draw_gt3_far(VECTOR *trans) {
    ScratchPad *sp = SCRATCHPAD;
    MapBlock *rec;
    MeshFaceGT3 *face;
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    POLY_GT3 *p;
    int i;
    int n;

    (void)trans;
    i = vis_lists.n_visible;
    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        if (rec->draw_flags & 3) {
            sp->header = MODEL_PARTS(sp->model) + rec->part;
            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        } else {
            sp->turn = rec->turn & 3;
            gte_SetLightMatrix(&sp->light->light[sp->turn]);
            sp->header = MODEL_PARTS(sp->model) + rec->part;
            sp->part_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
            sp->normals = sp->model + MODEL_HEADER_SIZE + sp->header->normals;
            face = (MeshFaceGT3 *)(sp->model + MODEL_HEADER_SIZE + sp->header->faces);
            face = (MeshFaceGT3 *)((u8 *)face + sp->header->n_ft3 * sizeof(MeshFaceFT3));
            face = (MeshFaceGT3 *)((u8 *)face + sp->header->n_ft4 * sizeof(MeshFaceFT4));
            n = sp->header->n_gt3;
            sp->faces_left = n;
            sp->part_faces += n;
            while (--sp->faces_left != -1) {
                v0 = PART_VERTEX(sp, face->i0);
                v1 = PART_VERTEX(sp, face->i1);
                v2 = PART_VERTEX(sp, face->i2);
                gte_ldsxy3(*(u_long *)&v0->sxy, *(u_long *)&v1->sxy, *(u_long *)&v2->sxy);
                gte_nclip();
                sp->part_rgb.cd = face->code | 0x34;
                gte_stopz(&sp->opz);
                if (sp->opz <= 0) {
                    face++;
                    continue;
                }

                gte_stsxy3_gt3(sp->prim);
                sp->near_z = sp->z_max = v0->z;
                if (sp->z_max < v1->z) {
                    sp->z_max = v1->z;
                }

                if (v1->z < sp->near_z) {
                    sp->near_z = v1->z;
                }

                if (sp->z_max < v2->z) {
                    sp->z_max = v2->z;
                }

                if (v2->z < sp->near_z) {
                    sp->near_z = v2->z;
                }

                sp->z_ot = (sp->z_max >> 5) + face->depth_bias;
                if (sp->z_ot >= 4096 || sp->z_ot < sp->face_count) {
                    face++;
                    continue;
                }

                p = (POLY_GT3 *)sp->prim;
                if (sp->prim_end < (u_long *)(p + 1)) {
                    return;
                }

                sp->prim = (u_long *)(p + 1);
                sp->part_prims++;
                p->clut = MESH_WORD_HI(face->uv0_clut);
                p->tpage = MESH_WORD_HI(face->uv1_tpage);
                gte_ldv3(sp->normals + face->n0, sp->normals + face->n1, sp->normals + face->n2);
                gte_ldrgb(&sp->part_rgb);
                gte_ncct();
                gte_strgb3(&p->r0, &p->r1, &p->r2);
                *(u_long *)&p->u0 = face->uv0_clut;
                *(u_long *)&p->u1 = face->uv1_tpage;
                *(u_short *)&p->u2 = face->uv2;
                face++;
                mesh_add_prim(sp->ot + sp->z_ot, p, 9);
            }

            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        }
    }
}

ADDRESS(0x80020588, 0x4f8)
void world_draw_gt4_far(VECTOR *trans) {
    ScratchPad *sp = SCRATCHPAD;
    MapBlock *rec;
    MeshFaceGT4 *face;
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    MeshVertex *v3;
    POLY_GT4 *p;
    int i;
    int n;

    (void)trans;
    i = vis_lists.n_visible;
    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        if (rec->draw_flags & 3) {
            sp->header = MODEL_PARTS(sp->model) + rec->part;
            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        } else {
            sp->turn = rec->turn & 3;
            gte_SetLightMatrix(&sp->light->light[sp->turn]);
            sp->header = MODEL_PARTS(sp->model) + rec->part;
            sp->part_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
            sp->normals = sp->model + MODEL_HEADER_SIZE + sp->header->normals;
            face = (MeshFaceGT4 *)(sp->model + MODEL_HEADER_SIZE + sp->header->faces);
            face = (MeshFaceGT4 *)((u8 *)face + sp->header->n_ft3 * sizeof(MeshFaceFT3));
            face = (MeshFaceGT4 *)((u8 *)face + sp->header->n_ft4 * sizeof(MeshFaceFT4));
            face = (MeshFaceGT4 *)((u8 *)face + sp->header->n_gt3 * sizeof(MeshFaceGT3));
            n = sp->header->n_gt4;
            sp->faces_left = n;
            sp->part_faces += n;
            while (--sp->faces_left != -1) {
                v0 = PART_VERTEX(sp, face->i0);
                v1 = PART_VERTEX(sp, face->i1);
                v2 = PART_VERTEX(sp, face->i2);
                gte_ldsxy3(*(u_long *)&v0->sxy, *(u_long *)&v1->sxy, *(u_long *)&v2->sxy);
                gte_nclip();
                sp->part_rgb.cd = face->code | 0x3c;
                gte_stopz(&sp->opz);
                v3 = PART_VERTEX(sp, face->i3);
                gte_stsxy3_gt4(sp->prim);
                gte_ldsxy0(*(u_long *)&v3->sxy);
                gte_nclip();
                gte_stopz(&sp->opz2);
                if (sp->opz <= 0 && sp->opz2 >= 0) {
                    face++;
                    continue;
                }

                gte_stsxy0(&((POLY_GT4 *)sp->prim)->x3);
                sp->near_z = sp->z_max = v0->z;
                if (sp->z_max < v1->z) {
                    sp->z_max = v1->z;
                }

                if (v1->z < sp->near_z) {
                    sp->near_z = v1->z;
                }

                if (sp->z_max < v2->z) {
                    sp->z_max = v2->z;
                }

                if (v2->z < sp->near_z) {
                    sp->near_z = v2->z;
                }

                if (sp->z_max < v3->z) {
                    sp->z_max = v3->z;
                }

                if (v3->z < sp->near_z) {
                    sp->near_z = v3->z;
                }

                sp->z_ot = (sp->z_max >> 5) + face->depth_bias;
                if (sp->z_ot >= 4096 || sp->z_ot < sp->face_count) {
                    face++;
                    continue;
                }

                p = (POLY_GT4 *)sp->prim;
                if (sp->prim_end < (u_long *)(p + 1)) {
                    return;
                }

                sp->prim = (u_long *)(p + 1);
                sp->part_prims++;
                p->clut = MESH_WORD_HI(face->uv0_clut);
                p->tpage = MESH_WORD_HI(face->uv1_tpage);
                gte_ldv3(sp->normals + face->n0, sp->normals + face->n1, sp->normals + face->n2);
                gte_ldrgb(&sp->part_rgb);
                gte_ncct();
                gte_strgb3(&p->r0, &p->r1, &p->r2);
                gte_ldv0(sp->normals + face->n3);
                gte_nccs();
                gte_strgb(&p->r3);
                *(u_long *)&p->u0 = face->uv0_clut;
                *(u_long *)&p->u1 = face->uv1_tpage;
                *(u_short *)&p->u2 = face->uv2;
                *(u_short *)&p->u3 = face->uv3;
                face++;
                /* 12 words, although a POLY_GT4 is 13. */
                mesh_add_prim(sp->ot + sp->z_ot, p, 12);
            }

            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        }
    }
}

/*
 * Draws the world: sets up the scratchpad for the visible records, builds
 * and culls the visible list, transforms every record's part, then runs
 * the far and near renderers and saves the counters and the packet cursor
 * back.
 *
 * The 0x90/0x92 halves (st.mesh_draw*'s prim_count) hold 240 and 320 here.
 */
ADDRESS(0x80020a80, 0x428)
void world_draw(void) {
    ScratchPad *sp = SCRATCHPAD;
    VECTOR trans[256];

    if (world_state.draw_collision) {
        sp->model = (u8 *)world_state.area_geometry[1];
    } else {
        sp->model = (u8 *)world_state.area_geometry[0];
    }

    sp->face_count = 4;
    sp->far_z = 4096;
    sp->ot = world_state.ot_cur;
    sp->prim = world_state.packet->cur;
    sp->prim_end = world_state.packet->end;
    sp->prim_count.halves[1] = 320;
    sp->prim_count.halves[0] = 240;
    sp->part_vertex_count = world_state.vertex_face_counts[0];
    sp->part_faces = world_state.vertex_face_counts[1];
    sp->saved_prim_count = world_state.prim_count;
    sp->part_prims = world_state.prim_alloc_count;
    sp->part_div_prims = world_state.div_prim_count;
    sp->unk1C4 = world_state.unk8330;
    sp->unk1CC = world_state.unk8334;
    sp->unk1D0 = world_state.unk8338[0];
    sp->unk1D4 = world_state.unk8338[1];
    sp->unk1D8 = world_state.unk8338[2];
    sp->unk1DC = world_state.unk8338[3];
    sp->unk1E0 = world_state.unk8338[4];
    MESH_TINT_LEVEL = rand();
    if (MESH_MODE & MESH_TINT_A) {
        if (MESH_MODE & MESH_TINT_SLOW) {
            sp->part_rgb.r = sp->part_rgb.g = sp->part_rgb.b = -120 - (MESH_TINT_LEVEL >> 13);
        } else {
            sp->part_rgb.r = sp->part_rgb.g = sp->part_rgb.b = -96 - (MESH_TINT_LEVEL >> 11);
        }
    } else {
        sp->part_rgb.r = sp->part_rgb.g = sp->part_rgb.b = 128;
    }

    if (MESH_MODE & MESH_TINT_A) {
        gte_SetFarColor(6, 4, 2);
    } else if (MESH_MODE & MESH_TINT_B) {
        gte_SetFarColor(2, 6, 6);
    } else {
        gte_SetFarColor(5, 5, 5);
    }

    vis_build_visible((u8 *)&viewer.position.vx);
    KF_PORT_HOOK(world_draw_pvs);
    vis_build_planes();
    vis_cull_by_range();
    gte_SetRotMatrix(&world_state.view_matrix);
    gte_SetTransMatrix(&world_state.view_matrix);
    world_transform_parts(trans);
    sp->light = world_state.light;
    gte_SetBackColor(sp->light->back.r, sp->light->back.g, sp->light->back.b);
    gte_SetColorMatrix(sp->light->color.m);
    sp->depth_cue_near = sp->light->depth_cue_near;
    sp->depth_cue_far = sp->light->depth_cue_far;
    sp->vertex_out = (u_long *)world_state.world_vertices;
    world_project_parts(trans);
    sp->vertex_out = (u_long *)world_state.world_vertices;
    world_draw_ft3_far(trans);
    sp->vertex_out = (u_long *)world_state.world_vertices;
    world_draw_ft4_far(trans);
    sp->vertex_out = (u_long *)world_state.world_vertices;
    world_draw_gt3_far(trans);
    sp->vertex_out = (u_long *)world_state.world_vertices;
    world_draw_gt4_far(trans);
    sp->vertex_out = (u_long *)world_state.world_vertices;
    world_draw_ft3_near(trans);
    sp->vertex_out = (u_long *)world_state.world_vertices;
    world_draw_ft4_near(trans);
    sp->vertex_out = (u_long *)world_state.world_vertices;
    world_draw_gt3_near(trans);
    sp->vertex_out = (u_long *)world_state.world_vertices;
    world_draw_gt4_near(trans);
    sp->vertex_out = (u_long *)world_state.world_vertices;
    KF_PORT_HOOK(world_draw, trans);
    world_state.vertex_face_counts[0] = sp->part_vertex_count;
    world_state.vertex_face_counts[1] = sp->part_faces;
    world_state.prim_alloc_count = sp->part_prims;
    world_state.prim_count = sp->saved_prim_count;
    world_state.div_prim_count = sp->part_div_prims;
    world_state.unk8330 = sp->unk1C4;
    world_state.unk8334 = sp->unk1CC;
    world_state.unk8338[0] = sp->unk1D0;
    world_state.unk8338[1] = sp->unk1D4;
    world_state.unk8338[2] = sp->unk1D8;
    world_state.unk8338[3] = sp->unk1DC;
    world_state.unk8338[4] = sp->unk1E0;
    world_state.packet->cur = sp->prim;
    world_state.packet->end = sp->prim_end;
}
