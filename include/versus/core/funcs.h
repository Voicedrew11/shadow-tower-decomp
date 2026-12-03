/*
 * VS.EXE functions called across reconstructed units. Most are VS's own
 * copies of ST.EXE functions; each comment names the ST twin.
 */
#ifndef VS_FUNCS_H
#define VS_FUNCS_H

#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBCD.H>
#include <LIBGTE.H>
#include <game/cd/cd.h>
#include <game/model/mesh.h>
#include <game/anim/anim.h>

/* vs.cd_queue_gfx: src/versus/cd/cd_queue.c (cd_*) and src/versus/gfx/frame.c (gfx_*) */
void cd_wait_frame(void);                 /* ST cd_wait_frame */
void gfx_begin_frame(void);                 /* ST gfx_begin_frame */
void gfx_end_frame(void);                 /* ST gfx_end_frame */
StCdRequest *cd_request_queue(int kind, CdlLOC *loc, u32 size, u8 *dest, StCdDone done); /* ST cd_request_queue */
int cd_archive_member_locate(int archive, int member, CdlLOC *loc); /* ST cd_archive_member_locate */
void gfx_flip(void);                 /* ST gfx_flip */
void gfx_draw_ot(void);                 /* ST gfx_draw_ot */

/* src/versus/anim/anim_set.c */
void anim_set_free(struct StAnimSet *set);
void anim_sets_free_all(void);
void *mem_alloc_main_ram(u32 size);           /* ST mem_alloc_checked */
void anim_set_alloc(struct StAnimSet **out);

/* src/versus/anim/anim_set.c */
int anim_set_pose(struct StAnimSet **setp, int id, int clip, u_long frame); /* ST anim_prepare_any + anim_set_pose */

/* src/versus/anim/anim_slots.c */
int anim_pose(struct StAnimSlot **slotp, int id, int clip, int frame); /* ST anim_prepare + anim_pose */

/* src/versus/model/model_mirror.c */
void model_draw_mirrored(void);

/* src/versus/anim/anim_vertices.c */
void vertices_sub(SVECTOR *dst, SVECTOR *from, SVECTOR *to, int count); /* ST vertices_sub */

/* The second renderer set (src/versus/model/mesh.c). */
void mesh_draw_ft3_nccs(int count, MeshFaceFT3 *face, u_long *ot);
void mesh_draw_ft4_nccs(int count, MeshFaceFT4 *face, u_long *ot);
void mesh_draw_gt3_nccs(int count, MeshFaceGT3 *face, u_long *ot);
void mesh_draw_gt4_nccs(int count, MeshFaceGT4 *face, u_long *ot);

/* src/versus/effect/sparks_burst.c */
void sparks_start_burst(int n);

/* src/versus/core/memory.c */
void loading_screen_step(void);                 /* ST loading_screen_step */
void *mem_alloc_checked(u32 size);            /* ST mem_alloc_checked */
u16 *copy_halfwords(u16 *dst, u16 *src, int count); /* ST copy_halfwords */
void *mem_alloc(u32 size);            /* ST mem_alloc */
void mem_free(void *p);              /* ST mem_free */

/* src/versus/cd/cd_read.c */
void cd_request_ready_callback(u_char status, u_char *result); /* ST cd_request_ready_callback */
void cd_request_sync_callback(u_char status, u_char *result); /* ST cd_request_sync_callback */
void cd_request_retire(StCdRequest *request); /* ST cd_request_retire */
u32 cd_loc_to_sector(CdlLOC *pos);           /* ST cd_loc_to_sector */
void cd_loc_add_sectors(CdlLOC *pos, int offset, CdlLOC *out); /* ST cd_loc_add_sectors */
int cd_checksum_mismatch(void *data, int sectors); /* ST cd_checksum_mismatch */
void cd_read_sectors(CdlLOC *loc, u_long *buf, int sectors); /* ST cd_read_sectors */
void cd_read_file_extent(u_long *buf, StFileExtent *file, u32 size); /* ST cd_read_file_extent */

/* src/versus/cd/cd_archive.c */
void cd_stop_drive(void);                 /* ST cd_stop_drive */
void cd_archive_open(u16 archive, char *name); /* ST cd_archive_open */

/* src/versus/core/main.c */
void tim_load_images_at(u_long *data, DVECTOR *pos, DVECTOR *clut_pos);

/* src/versus/anim/anim_set.c */
void *mem_alloc_main_ram(u32 size);            /* malloc, NULL outside main RAM */

/* src/versus/gfx/tim_async.c */
int cd_queue_busy(void);

/* src/versus/gfx/frame.c */
void clear_vram(void);

/* src/versus/cd/cd_archive.c */
void cd_init(void);

/* src/versus/model/mesh.c */
void mesh_draw_part_nccs(u_short part);

/* VS main module callees (src/versus/core/main.c). */
void *copy_words(void *dst, void *src, int count);     /* src/versus/core/memory.c */
void sound_bank_open(int bank);                            /* src/versus/sound/xa.c */
void tim_load_images_shifted(u_long *data, int page, int clut_y);  /* src/versus/gfx/tim.c */
void fighter_offset_textures(int id);                              /* src/versus/gfx/tim.c */
void pad_clear_input(void);                                /* src/versus/core/system.c */
int card_check_saves_changed(void);                                 /* src/versus/save/card.c */
void anim_set_register(u16 id, StAnimFile *file);            /* src/versus/anim/anim_set.c */
void anim_register(u16 id, StAnimFile *file);            /* src/versus/anim/anim_slots.c */
void model_fixup_face_indices(Model *model);                       /* src/versus/anim/anim_set.c */
int load_file(u_long *buf, char *name, u32 size);    /* src/versus/cd/cd_read.c */
void rcnt2_handler(void);                                /* src/versus/core/system.c */
void vsync_handler(void);                                /* src/versus/core/system.c */
void sound_init(void);                                /* src/versus/sound/sound.c */
void cd_open_vs_archives(void);                                /* src/versus/core/main.c */
void load_menu_sound_bank(void);                                /* src/versus/sound/menu_sound.c */
void gfx_setup_320x240(void);                                /* src/versus/gfx/display.c */
void gfx_setup_640x240(void);                                /* src/versus/gfx/display.c */
int menu_vs_setup_run(void);                                 /* not reconstructed */
int match_award_requested_item(int won, int again);                   /* not reconstructed */
void gfx_init(void);                                /* src/versus/core/main.c */
void round_draw_frame(void);                                /* src/versus/core/main.c */
void round_play(void);                                /* src/versus/core/main.c */
void match_load_resources(void);                                /* src/versus/core/main.c */
void match_end_screen_run(void);                                /* src/versus/core/main.c */
void camera_update(void);                                /* src/versus/core/main.c */
void fighters_load_round(void);                                /* src/versus/core/main.c */
void xa_cue_bgm(int channel);                         /* src/versus/sound/xa.c */
void fighter_set_semi_trans(int id, int mode);                    /* src/versus/gfx/tim.c */
void debug_pan_display(void);                                /* src/versus/core/system.c */
void fighters_play_anim_sounds(void);                                /* src/versus/sound/sound.c */
void sparks_clear_all(void);                                /* src/versus/effect/sparks_clear.c */
int fighters_push_apart(void);                                 /* src/versus/fighter/fighter_push.c */
int fighter_is_out_of_bounds(int id);                               /* src/versus/fighter/fighter_damage.c */
void effects_clear(void);                                /* src/versus/effect/effect_update.c */
void effects_run(void);                                /* src/versus/effect/effect_update.c */
void fighter_update(int id);                              /* not reconstructed */
int effect_attack_move(int arg0, u_long height, int spin);    /* src/versus/effect/effect_move.c */
#ifndef VS_APPLY_ATTACK_HIT_PROMOTED /* vs.fighter_control declares its own (int, int) view */
void fighter_apply_attack_hit(u8 id, u8 attack);                    /* src/versus/fighter/fighter_damage.c */
#endif
void anim_set_node_vertex(int id, int node, int index, VECTOR *out); /* src/versus/anim/anim_set.c */
int anim_get_vertex(int id, int part, int frame, int index, SVECTOR *out); /* src/versus/anim/anim_get_vertex.c */

#endif
