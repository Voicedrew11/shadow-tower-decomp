/*
 * World block drawers, near pass: transforms and projects the parts of the
 * visible blocks, then draws each face kind lit and depth-cued, with its two
 * tint callbacks. world_project_parts is one of the decomp's two non-exact
 * functions. PART_VERTEX, which world_draw_far.c uses too, comes from
 * <game/world/world_draw_local.h>.
 * Part of ST.EXE object st.render (config/units.toml lists its sources).
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <psyq/divpoly.h>
#include <game/core/data.h>
#include <game/gfx/gfx.h>
#include <INLINE_C.H>
#include <game/core/scratch.h>
#include <game/model/mesh.h>
#include <game/world/vis.h>
#include <game/world/world.h>
#include <game/world/world_draw_local.h>

/*
 * Transforms each visible record's position into camera space for its
 * part's translation. The viewer-relative offset is halved until it fits
 * an SVECTOR, rotated with RTV0TR, and the result scaled back up.
 */
ADDRESS(0x8001cb88, 0x270)
void world_transform_parts(VECTOR *trans) {
    ScratchPad *sp = SCRATCHPAD;
    MapBlock *rec;
    int i;

    i = vis_lists.n_visible;
    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        sp->x = rec->cell_x << 12;
        sp->y = (rec->cell_y << 12) + ((rec->y_offset - 128) << 7);
        sp->z = rec->cell_z << 12;
        sp->x = sp->x - viewer.position.vx;
        sp->y = sp->y - (viewer.position.vy + viewer.bob_offset + viewer.eye_height_adjust);
        sp->z = sp->z - viewer.position.vz;
        sp->part_shift = 0;
        while (sp->x > 32767 || sp->x < -0x8000 || sp->y > 32767 || sp->y < -0x8000 ||
                sp->z > 32767 || sp->z < -0x8000) {
            sp->x >>= 1;
            sp->y >>= 1;
            sp->z >>= 1;
            sp->part_shift++;
        }

        sp->part_offset.vx = sp->x;
        sp->part_offset.vy = sp->y;
        sp->part_offset.vz = sp->z;
        gte_ldv0(&sp->part_offset);
        gte_rtv0tr();
        gte_stlvnl(&sp->part_pos);
        gte_stflg(&sp->flag);
        trans[i].pad = sp->part_shift;
        while (--sp->part_shift != -1) {
            sp->part_pos.vx <<= 1;
            sp->part_pos.vy <<= 1;
            sp->part_pos.vz <<= 1;
        }

        trans[i].vx = sp->part_pos.vx;
        trans[i].vy = sp->part_pos.vy;
        trans[i].vz = sp->part_pos.vz;
    }
}

/*
 * Projects each visible record's part vertices (RTPT in threes, then RTPS)
 * into the shared transformed-vertex buffer, with a depth-cue value from
 * the lighting's near/far depths (ScratchPad.depth_cue_near/depth_cue_far).
 */
/*
 * Not exact (same size, same instructions): retail keeps the part_vertex_start copy
 * (`lw v0,52(t0)` ... `sw v0,56(t0)`) behind the two vertex pointer stores;
 * here sched1 lifts it above the header->vertices load, which swaps v0/v1
 * in between. In the sched1 trace the copy's store has priority 4 (a load
 * at depth 3 plus its latency) against 5 for the vertex stores (their
 * chain starts with the rec->part load), so it is placed after them in
 * the backward pass; retail needs it at 5 or tied. Ruled out: every order
 * of the five header statements, scratch variables for the copied value,
 * `*(T *)&field` spellings, moving the n_vertices read ahead of the copy.
 * Retail's final order (`lw v0,52; sw 60; sw 64; sw v0,56`) is what sched2
 * makes of "vertex stores, then the copy" once sched1 leaves the copy
 * last; the copy's store is free of every other insn in sched1 (same
 * constant base, other offsets), so only its priority places it. A test
 * build whose scratch base sched1 cannot resolve adds the store's
 * dependence on the header->vertices load and still leaves it ahead of
 * the vertex stores, so the base is not the cause. With retail's sched1
 * order local-alloc gives every register by itself (offset v0, model and
 * sum v1, unk34 v0, header reload a0), but only while all of them are
 * single-death block locals: one variable shared by the copy and the
 * offset or the sum does order the copy last, yet has two deaths, goes to
 * global-alloc and takes a0/a1 (or pulls unk34 into v1).
 * Narrowed since: priority alone is not enough. With the copy's store at
 * 5 or more it is picked first, but its load is a boosted temporary that
 * is blocked behind the two vertex stores and then lands above the sum,
 * where the offset still holds v0. Retail needs the load itself to wait
 * for the sum (the header reload in a0 shows the offset and the model
 * are block locals there, so no variable is shared), and sched1 has no
 * memory or register rule that gives it for these addresses.
 */
ADDRESS(0x8001cdf8, 0x42c)
void world_project_parts(VECTOR *trans) {
    ScratchPad *sp = SCRATCHPAD;
    MapBlock *rec;
    MeshVertex *out;
    SVECTOR *in;
    int i;
    int n;

    i = vis_lists.n_visible;
    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        sp->turn = rec->turn & 3;
        gte_SetRotMatrix(&world_state.view_quarter_turns[sp->turn]);
        gte_SetTransVector(&trans[i]);
        sp->header = MODEL_PARTS(sp->model) + rec->part;
        sp->vertices = sp->part_vertices = sp->model + MODEL_HEADER_SIZE + sp->header->vertices;
        sp->part_vertex_start = sp->vertex_out;
        n = sp->header->n_vertices / 3;
        out = (MeshVertex *)sp->vertex_out;
        in = (SVECTOR *)sp->part_vertices;
        while (n--) {
            gte_ldv3c(in);
            gte_rtpt();
            gte_stsxy3(&out[0].sxy, &out[1].sxy, &out[2].sxy);
            gte_stsz3(&out[0].z, &out[1].z, &out[2].z);
            if (sp->depth_cue_near != sp->depth_cue_far) {
                out[0].p = ((out[0].z - sp->depth_cue_near) << 12) /
                           (sp->depth_cue_far - sp->depth_cue_near);
                out[1].p = ((out[1].z - sp->depth_cue_near) << 12) /
                           (sp->depth_cue_far - sp->depth_cue_near);
                out[2].p = ((out[2].z - sp->depth_cue_near) << 12) /
                           (sp->depth_cue_far - sp->depth_cue_near);
            } else {
                out[0].p = 0;
                out[1].p = 0;
                out[2].p = 0;
            }

            if (out[0].p < 0) {
                out[0].p = 0;
            }

            if (out[1].p < 0) {
                out[1].p = 0;
            }

            if (out[2].p < 0) {
                out[2].p = 0;
            }

            out += 3;
            in += 3;
        }

        n = sp->header->n_vertices % 3;
        while (n--) {
            gte_ldv0(in);
            gte_rtps();
            gte_stsxy(&out->sxy);
            gte_stsz(&out->z);
            if (sp->depth_cue_near != sp->depth_cue_far) {
                out->p = ((out->z - sp->depth_cue_near) << 12) /
                         (sp->depth_cue_far - sp->depth_cue_near);
            } else {
                out->p = 0;
            }

            if (out->p > 4065) {
                out->p = 4065;
            }

            if (out->p < 0) {
                out->p = 0;
            }

            out++;
            in++;
        }

        sp->part_vertex_count += sp->header->n_vertices;
        sp->vertex_out =
                (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
    }
}

ADDRESS(0x8001d224, 0x40)
void world_ft3_tint_a(CVECTOR *rgb) {
    if (rgb->b > 85) {
        rgb->b = 85;
    }

    rgb->r = rgb->b * 3;
    rgb->g = rgb->b * 2;
}

ADDRESS(0x8001d264, 0x44)
void world_ft3_tint_b(CVECTOR *rgb) {
    if (rgb->r > 85) {
        rgb->r = 85;
    }

    rgb->b = rgb->r * 3;
    rgb->g = rgb->r * 3;
}

ADDRESS(0x8001d2a8, 0x838)
void world_draw_ft3_near(VECTOR *trans) {
    ScratchPad *sp = SCRATCHPAD;
    DIVPOLYGON3 div;
    void (*tint)(CVECTOR *);
    MapBlock *rec;
    MeshFaceFT3 *face;
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    POLY_GT3 *p;
    int i;
    int n;
    int t;

    tint = 0;
    i = vis_lists.n_visible;
    if (MESH_MODE & MESH_TINT_A) {
        tint = world_ft3_tint_a;
    } else if (MESH_MODE & MESH_TINT_B) {
        tint = world_ft3_tint_b;
    }

    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        if (!(rec->draw_flags & 3)) {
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

                if (sp->opz > 16384) {
                    div.ndiv = 1;
                    if (sp->opz > 0x8000) {
                        div.ndiv = 2;
                        if (sp->opz > 0x10000) {
                            div.ndiv = 3;
                        }
                    }

                    div.pih = 320;
                    div.piv = 240;
                    div.clut = MESH_WORD_HI(face->uv0_clut);
                    div.tpage = MESH_WORD_HI(face->uv1_tpage);
                    gte_ldv0(sp->normals + face->normal);
                    gte_ldrgb(&sp->part_rgb);
                    gte_nccs();
                    gte_strgb(&sp->nclip_v0.rgb);
                    gte_ldrgb(&sp->nclip_v0.rgb);
                    gte_lddp(v0->p);
                    gte_dpcs();
                    gte_strgb(&div.r0.c);
                    gte_lddp(v1->p);
                    gte_dpcs();
                    gte_strgb(&div.r1.c);
                    gte_lddp(v2->p);
                    gte_dpcs();
                    gte_strgb(&div.r2.c);
                    if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                        tint(&div.r0.c);
                        tint(&div.r1.c);
                        tint(&div.r2.c);
                    }

                    gte_SetRotMatrix(&world_state.view_quarter_turns[sp->turn]);
                    gte_SetTransVector(&trans[i]);
                    div.rgbc = sp->part_rgb;
                    div.cr[0].r0 = &div.r0;
                    div.cr[0].r1 = &div.r1;
                    div.cr[0].r2 = &div.r2;
                    div.ot = sp->ot + sp->z_ot;
                    div.r0.sxy = v0->sxy;
                    div.r1.sxy = v1->sxy;
                    div.r2.sxy = v2->sxy;
                    div.r0.sz = v0->z;
                    div.r1.sz = v1->z;
                    div.r2.sz = v2->z;
                    div.r0.v = *(SVECTOR *)(sp->part_vertices + face->i0);
                    div.r1.v = *(SVECTOR *)(sp->part_vertices + face->i1);
                    div.r2.v = *(SVECTOR *)(sp->part_vertices + face->i2);
                    ((u_long *)&div.r0)[2] = face->uv0_clut;
                    ((u_long *)&div.r1)[2] = face->uv1_tpage;
                    ((u_long *)&div.r2)[2] = *(u_long *)&face->uv2;
                    face++;
                    sp->prim = RCpolyGT3((POLY_GT3 *)sp->prim, &div);
                    sp->part_div_prims += (1 << div.ndiv) << div.ndiv;
                } else {
                    p = (POLY_GT3 *)sp->prim;
                    if (sp->prim_end < (u_long *)(p + 1)) {
                        return;
                    }

                    sp->prim = (u_long *)(p + 1);
                    sp->part_prims++;
                    gte_ldv0(sp->normals + face->normal);
                    gte_ldrgb(&sp->part_rgb);
                    gte_nccs();
                    *(u_long *)&p->u0 = face->uv0_clut;
                    *(u_long *)&p->u1 = face->uv1_tpage;
                    gte_strgb(&sp->nclip_v0.rgb);
                    gte_ldrgb(&sp->nclip_v0.rgb);
                    gte_lddp(v0->p);
                    gte_dpcs();
                    *(u_short *)&p->u2 = face->uv2;
                    gte_strgb(&p->r0);
                    gte_lddp(v1->p);
                    gte_dpcs();
                    mesh_set_tag(sp->ot + sp->z_ot, p, 9);
                    gte_strgb(&p->r1);
                    gte_lddp(v2->p);
                    gte_dpcs();
                    mesh_set_ot(sp->ot + sp->z_ot, p);
                    gte_strgb(&p->r2);
                    if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                        tint((CVECTOR *)&p->r0);
                        tint((CVECTOR *)&p->r1);
                        tint((CVECTOR *)&p->r2);
                    }

                    face++;
                }
            }

            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        }
    }
}

ADDRESS(0x8001dae0, 0x40)
void world_ft4_tint_a(CVECTOR *rgb) {
    if (rgb->b > 85) {
        rgb->b = 85;
    }

    rgb->r = rgb->b * 3;
    rgb->g = rgb->b * 2;
}

ADDRESS(0x8001db20, 0x44)
void world_ft4_tint_b(CVECTOR *rgb) {
    if (rgb->r > 85) {
        rgb->r = 85;
    }

    rgb->b = rgb->r * 3;
    rgb->g = rgb->r * 3;
}

ADDRESS(0x8001db64, 0x9b8)
void world_draw_ft4_near(VECTOR *trans) {
    ScratchPad *sp = SCRATCHPAD;
    DIVPOLYGON4 div;
    void (*tint)(CVECTOR *);
    MapBlock *rec;
    MeshFaceFT4 *face;
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    MeshVertex *v3;
    POLY_GT4 *p;
    int i;
    int n;
    int t;

    tint = 0;
    i = vis_lists.n_visible;
    if (MESH_MODE & MESH_TINT_A) {
        tint = world_ft4_tint_a;
    } else if (MESH_MODE & MESH_TINT_B) {
        tint = world_ft4_tint_b;
    }

    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        if (!(rec->draw_flags & 3)) {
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

                if (sp->opz > 16384 || sp->opz2 < -16384) {
                    div.ndiv = 1;
                    if (sp->opz > 0x8000 || sp->opz2 < -0x8000) {
                        div.ndiv = 2;
                    }

                    div.pih = 320;
                    div.piv = 240;
                    div.clut = MESH_WORD_HI(face->uv0_clut);
                    div.tpage = MESH_WORD_HI(face->uv1_tpage);
                    gte_ldv0(sp->normals + face->normal);
                    gte_ldrgb(&sp->part_rgb);
                    gte_nccs();
                    gte_strgb(&sp->nclip_v0.rgb);
                    gte_ldrgb(&sp->nclip_v0.rgb);
                    gte_lddp(v0->p);
                    gte_dpcs();
                    gte_strgb(&div.r0.c);
                    gte_lddp(v1->p);
                    gte_dpcs();
                    gte_strgb(&div.r1.c);
                    gte_lddp(v2->p);
                    gte_dpcs();
                    gte_strgb(&div.r2.c);
                    gte_lddp(v3->p);
                    gte_dpcs();
                    gte_strgb(&div.r3.c);
                    if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                        tint(&div.r0.c);
                        tint(&div.r1.c);
                        tint(&div.r2.c);
                        tint(&div.r3.c);
                    }

                    gte_SetRotMatrix(&world_state.view_quarter_turns[sp->turn]);
                    gte_SetTransVector(&trans[i]);
                    div.rgbc = sp->part_rgb;
                    div.cr[0].r0 = &div.r0;
                    div.cr[0].r1 = &div.r1;
                    div.cr[0].r2 = &div.r2;
                    div.cr[0].r3 = &div.r3;
                    div.ot = sp->ot + sp->z_ot;
                    div.r0.sxy = v0->sxy;
                    div.r1.sxy = v1->sxy;
                    div.r2.sxy = v2->sxy;
                    div.r3.sxy = v3->sxy;
                    div.r0.sz = v0->z;
                    div.r1.sz = v1->z;
                    div.r2.sz = v2->z;
                    div.r3.sz = v3->z;
                    div.r0.v = *(SVECTOR *)(sp->part_vertices + face->i0);
                    div.r1.v = *(SVECTOR *)(sp->part_vertices + face->i1);
                    div.r2.v = *(SVECTOR *)(sp->part_vertices + face->i2);
                    div.r3.v = *(SVECTOR *)(sp->part_vertices + face->i3);
                    ((u_long *)&div.r0)[2] = face->uv0_clut;
                    ((u_long *)&div.r1)[2] = face->uv1_tpage;
                    ((u_long *)&div.r2)[2] = *(u_long *)&face->uv2;
                    ((u_long *)&div.r3)[2] = *(u_long *)&face->uv3;
                    face++;
                    sp->prim = RCpolyGT4((POLY_GT4 *)sp->prim, &div);
                    sp->part_div_prims += (1 << div.ndiv) << div.ndiv;
                } else {
                    p = (POLY_GT4 *)sp->prim;
                    if (sp->prim_end < (u_long *)(p + 1)) {
                        return;
                    }

                    sp->prim = (u_long *)(p + 1);
                    sp->part_prims++;
                    gte_ldv0(sp->normals + face->normal);
                    gte_ldrgb(&sp->part_rgb);
                    gte_nccs();
                    *(u_long *)&p->u0 = face->uv0_clut;
                    *(u_long *)&p->u1 = face->uv1_tpage;
                    gte_strgb(&sp->nclip_v0.rgb);
                    gte_ldrgb(&sp->nclip_v0.rgb);
                    gte_lddp(v0->p);
                    gte_dpcs();
                    *(u_short *)&p->u2 = face->uv2;
                    gte_strgb(&p->r0);
                    gte_lddp(v1->p);
                    gte_dpcs();
                    *(u_short *)&p->u3 = face->uv3;
                    gte_strgb(&p->r1);
                    gte_lddp(v2->p);
                    gte_dpcs();
                    mesh_set_tag(sp->ot + sp->z_ot, p, 12);
                    gte_strgb(&p->r2);
                    gte_lddp(v3->p);
                    gte_dpcs();
                    mesh_set_ot(sp->ot + sp->z_ot, p);
                    gte_strgb(&p->r3);
                    if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                        tint((CVECTOR *)&p->r0);
                        tint((CVECTOR *)&p->r1);
                        tint((CVECTOR *)&p->r2);
                        tint((CVECTOR *)&p->r3);
                    }

                    face++;
                }
            }

            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        }
    }
}

ADDRESS(0x8001e51c, 0x40)
void world_gt3_tint_a(CVECTOR *rgb) {
    if (rgb->b > 85) {
        rgb->b = 85;
    }

    rgb->r = rgb->b * 3;
    rgb->g = rgb->b * 2;
}

ADDRESS(0x8001e55c, 0x44)
void world_gt3_tint_b(CVECTOR *rgb) {
    if (rgb->r > 85) {
        rgb->r = 85;
    }

    rgb->b = rgb->r * 3;
    rgb->g = rgb->r * 3;
}

ADDRESS(0x8001e5a0, 0x888)
void world_draw_gt3_near(VECTOR *trans) {
    ScratchPad *sp = SCRATCHPAD;
    DIVPOLYGON3 div;
    void (*tint)(CVECTOR *);
    MapBlock *rec;
    MeshFaceGT3 *face;
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    POLY_GT3 *p;
    int i;
    int n;

    tint = 0;
    i = vis_lists.n_visible;
    if (MESH_MODE & MESH_TINT_A) {
        tint = world_gt3_tint_a;
    } else if (MESH_MODE & MESH_TINT_B) {
        tint = world_gt3_tint_b;
    }

    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        if (!(rec->draw_flags & 3)) {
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

                if (sp->opz > 16384) {
                    div.ndiv = 1;
                    if (sp->opz > 0x8000) {
                        div.ndiv = 2;
                        if (sp->opz > 0x10000) {
                            div.ndiv = 3;
                        }
                    }

                    div.pih = 320;
                    div.piv = 240;
                    div.clut = MESH_WORD_HI(face->uv0_clut);
                    div.tpage = MESH_WORD_HI(face->uv1_tpage);
                    gte_ldrgb(&sp->part_rgb);
                    gte_ldv0(sp->normals + face->n0);
                    gte_lddp(v0->p);
                    gte_ncds();
                    gte_strgb(&div.r0.c);
                    gte_ldv0(sp->normals + face->n1);
                    gte_lddp(v1->p);
                    gte_ncds();
                    gte_strgb(&div.r1.c);
                    gte_ldv0(sp->normals + face->n2);
                    gte_lddp(v2->p);
                    gte_ncds();
                    gte_strgb(&div.r2.c);
                    if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                        tint(&div.r0.c);
                        tint(&div.r1.c);
                        tint(&div.r2.c);
                    }

                    gte_SetRotMatrix(&world_state.view_quarter_turns[sp->turn]);
                    gte_SetTransVector(&trans[i]);
                    div.rgbc = sp->part_rgb;
                    div.cr[0].r0 = &div.r0;
                    div.cr[0].r1 = &div.r1;
                    div.cr[0].r2 = &div.r2;
                    div.ot = sp->ot + sp->z_ot;
                    div.r0.sxy = v0->sxy;
                    div.r1.sxy = v1->sxy;
                    div.r2.sxy = v2->sxy;
                    div.r0.sz = v0->z;
                    div.r1.sz = v1->z;
                    div.r2.sz = v2->z;
                    div.r0.v = *(SVECTOR *)(sp->part_vertices + face->i0);
                    div.r1.v = *(SVECTOR *)(sp->part_vertices + face->i1);
                    div.r2.v = *(SVECTOR *)(sp->part_vertices + face->i2);
                    ((u_long *)&div.r0)[2] = face->uv0_clut;
                    ((u_long *)&div.r1)[2] = face->uv1_tpage;
                    ((u_long *)&div.r2)[2] = *(u_long *)&face->uv2;
                    face++;
                    sp->prim = RCpolyGT3((POLY_GT3 *)sp->prim, &div);
                    sp->part_div_prims += (1 << div.ndiv) << div.ndiv;
                } else {
                    p = (POLY_GT3 *)sp->prim;
                    if (sp->prim_end < (u_long *)(p + 1)) {
                        return;
                    }

                    sp->prim = (u_long *)(p + 1);
                    sp->part_prims++;
                    gte_ldrgb(&sp->part_rgb);
                    gte_ldv0(sp->normals + face->n0);
                    gte_lddp(v0->p);
                    *(u_long *)&p->u0 = face->uv0_clut;
                    gte_ncds_b();
                    *(u_long *)&p->u1 = face->uv1_tpage;
                    *(u_short *)&p->u2 = face->uv2;
                    gte_strgb(&p->r0);
                    gte_ldv0(sp->normals + face->n1);
                    gte_lddp(v1->p);
                    gte_ncds();
                    mesh_set_tag(sp->ot + sp->z_ot, p, 9);
                    gte_strgb(&p->r1);
                    gte_ldv0(sp->normals + face->n2);
                    gte_lddp(v2->p);
                    gte_ncds();
                    mesh_set_ot(sp->ot + sp->z_ot, p);
                    gte_strgb(&p->r2);
                    if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                        tint((CVECTOR *)&p->r0);
                        tint((CVECTOR *)&p->r1);
                        tint((CVECTOR *)&p->r2);
                    }

                    face++;
                }
            }

            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        }
    }
}

ADDRESS(0x8001ee28, 0x40)
void world_gt4_tint_a(CVECTOR *rgb) {
    if (rgb->b > 85) {
        rgb->b = 85;
    }

    rgb->r = rgb->b * 3;
    rgb->g = rgb->b * 2;
}

ADDRESS(0x8001ee68, 0x44)
void world_gt4_tint_b(CVECTOR *rgb) {
    if (rgb->r > 85) {
        rgb->r = 85;
    }

    rgb->b = rgb->r * 3;
    rgb->g = rgb->r * 3;
}

ADDRESS(0x8001eeac, 0xaa8)
void world_draw_gt4_near(VECTOR *trans) {
    ScratchPad *sp = SCRATCHPAD;
    DIVPOLYGON4 div;
    MapBlock *rec;
    MeshFaceGT4 *face;
    MeshVertex *v0;
    MeshVertex *v1;
    MeshVertex *v2;
    MeshVertex *v3;
    POLY_GT4 *p;
    int i;
    void (*tint)(CVECTOR *);
    int n;

    tint = 0;
    i = vis_lists.n_visible;
    if (MESH_MODE & MESH_TINT_A) {
        tint = world_gt4_tint_a;
    } else if (MESH_MODE & MESH_TINT_B) {
        tint = world_gt4_tint_b;
    }

    while (i--) {
        rec = &vis_records[vis_lists.visible[i]];
        if (!(rec->draw_flags & 3)) {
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
                gte_stsxy3_gt4(sp->prim);
                v3 = PART_VERTEX(sp, face->i3);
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

                if (sp->opz > 16384 || sp->opz2 < -16384) {
                    div.ndiv = 1;
                    if (sp->opz > 0x8000 || sp->opz2 < -0x8000) {
                        div.ndiv = 2;
                        if (sp->opz > 0x10000 || sp->opz2 < -0x10000) {
                            div.ndiv = 3;
                        }
                    }

                    div.pih = 320;
                    div.piv = 240;
                    div.clut = MESH_WORD_HI(face->uv0_clut);
                    div.tpage = MESH_WORD_HI(face->uv1_tpage);
                    gte_ldrgb(&sp->part_rgb);
                    gte_ldv0(sp->normals + face->n0);
                    gte_lddp(v0->p);
                    gte_ncds();
                    gte_strgb(&div.r0.c);
                    gte_ldv0(sp->normals + face->n1);
                    gte_lddp(v1->p);
                    gte_ncds();
                    gte_strgb(&div.r1.c);
                    gte_ldv0(sp->normals + face->n2);
                    gte_lddp(v2->p);
                    gte_ncds();
                    gte_strgb(&div.r2.c);
                    gte_ldv0(sp->normals + face->n3);
                    gte_lddp(v3->p);
                    gte_ncds();
                    gte_strgb(&div.r3.c);
                    if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                        tint(&div.r0.c);
                        tint(&div.r1.c);
                        tint(&div.r2.c);
                        tint(&div.r3.c);
                    }

                    gte_SetRotMatrix(&world_state.view_quarter_turns[sp->turn]);
                    gte_SetTransVector(&trans[i]);
                    div.rgbc = sp->part_rgb;
                    div.cr[0].r0 = &div.r0;
                    div.cr[0].r1 = &div.r1;
                    div.cr[0].r2 = &div.r2;
                    div.cr[0].r3 = &div.r3;
                    div.ot = sp->ot + sp->z_ot;
                    div.r0.sxy = v0->sxy;
                    div.r1.sxy = v1->sxy;
                    div.r2.sxy = v2->sxy;
                    div.r3.sxy = v3->sxy;
                    div.r0.sz = v0->z;
                    div.r1.sz = v1->z;
                    div.r2.sz = v2->z;
                    div.r3.sz = v3->z;
                    div.r0.v = *(SVECTOR *)(sp->part_vertices + face->i0);
                    div.r1.v = *(SVECTOR *)(sp->part_vertices + face->i1);
                    div.r2.v = *(SVECTOR *)(sp->part_vertices + face->i2);
                    div.r3.v = *(SVECTOR *)(sp->part_vertices + face->i3);
                    ((u_long *)&div.r0)[2] = face->uv0_clut;
                    ((u_long *)&div.r1)[2] = face->uv1_tpage;
                    ((u_long *)&div.r2)[2] = *(u_long *)&face->uv2;
                    ((u_long *)&div.r3)[2] = *(u_long *)&face->uv3;
                    face++;
                    sp->prim = RCpolyGT4((POLY_GT4 *)sp->prim, &div);
                    sp->part_div_prims += (1 << div.ndiv) << div.ndiv;
                } else {
                    p = (POLY_GT4 *)sp->prim;
                    if (sp->prim_end < (u_long *)(p + 1)) {
                        return;
                    }

                    sp->prim = (u_long *)(p + 1);
                    sp->part_prims++;
                    gte_ldrgb(&sp->part_rgb);
                    gte_ldv0(sp->normals + face->n0);
                    gte_lddp(v0->p);
                    *(u_long *)&p->u0 = face->uv0_clut;
                    gte_ncds_b();
                    *(u_long *)&p->u1 = face->uv1_tpage;
                    *(u_short *)&p->u2 = face->uv2;
                    gte_strgb(&p->r0);
                    gte_ldv0(sp->normals + face->n1);
                    gte_lddp(v1->p);
                    gte_ncds();
                    *(u_short *)&p->u3 = face->uv3;
                    gte_strgb(&p->r1);
                    gte_ldv0(sp->normals + face->n2);
                    gte_lddp(v2->p);
                    gte_ncds();
                    mesh_set_tag(sp->ot + sp->z_ot, p, 12);
                    gte_strgb(&p->r2);
                    gte_ldv0(sp->normals + face->n3);
                    gte_lddp(v3->p);
                    gte_ncds();
                    mesh_set_ot(sp->ot + sp->z_ot, p);
                    gte_strgb(&p->r3);
                    if (MESH_MODE & (MESH_TINT_A | MESH_TINT_B)) {
                        tint((CVECTOR *)&p->r0);
                        tint((CVECTOR *)&p->r1);
                        tint((CVECTOR *)&p->r2);
                        tint((CVECTOR *)&p->r3);
                    }

                    face++;
                }
            }

            sp->vertex_out =
                    (u_long *)((u8 *)sp->vertex_out + sp->header->n_vertices * sizeof(MeshVertex));
        }
    }
}
