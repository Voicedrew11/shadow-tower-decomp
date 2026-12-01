/*
 * VS.EXE: the versus start-up module (WIP): sound, CD and TIM helpers, the
 * fighters' load and animation sounds, the graphics start-up and round
 * camera, the round's frame and loop, the end-of-match screens and main.
 * One translation unit: retail lays out its constants (0x80011000, the
 * file names here and main's strings) before its switch tables
 * (0x800110a0, fighters_play_anim_sounds's and then round_draw_frame's), the order cc1
 * writes one object's read-only data in. $gp-relative accesses to the
 * round state, so -G8.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>

/* The first side's requested item and rounds won: one-word tentative
 * definitions ahead of versus/core/data.h, whose shared declarations leave the
 * extent open (lineup_screen_draw and hud_draw_round_wins index both sides from
 * them), so that ASPSX addresses them $gp-relative. */
s32 requested_items[1];
s32 round_wins[1];

#include <psyq/libc.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <LIBCD.H>
#include <LIBSPU.H>
#include <LIBSND.H>
#include <LIBSN.H>
#include <game/model/mesh.h>
#include <game/anim/anim.h>
#include <versus/core/data.h>
#include <versus/core/buffer.h>
#include <versus/core/pad.h>
#include <versus/core/scratch.h>
#include <versus/sound/sound.h>
#include <versus/core/funcs.h>
#include <INLINE_C.H>
#include <versus/menu/menu.h>
#include <versus/core/main.h>
#include <psyq/kernel.h>
#include <LIBPAD.H>
#include <LIBMCRD.H>
#include <game/core/data.h>

/* The module's constants (the archive and music file names, the frame
 * statistics' format strings and main's file name), then its switch tables
 * (fighters_play_anim_sounds's and round_draw_frame's phase table). */
RODATA(0x80011000, 0x110)

/* The model renderers' light scale (fighter_draw_skeletal, fighter_draw_vertex_anim and
 * model_draw_part_at scale their light matrix by it). */
DATA(0x8005b2a8, 0x10, ".data")
VECTOR light_scale = {ONE, ONE, ONE};

/*
 * An identity matrix nothing references (retail keeps it after the scale).
 * Most likely the counterpart of ST.EXE's identity_matrix, the initialized
 * identity ST's model draws and anim_set_node_vertex read: VS's
 * anim_set_node_vertex (anim_set_node_vertex) composes from a local identity
 * instead, which leaves this one unused.
 */
DATA(0x8005b2b8, 0x20, ".data")
MATRIX identity_matrix = {{{ONE, 0, 0}, {0, ONE, 0}, {0, 0, ONE}}, {0, 0, 0}};

/* Rotation offsets the model draw adds to the fighter's x and y angles
 * (the model renderers read them absolutely: they are not theirs). */
DATA(0x80063218, 0x4, ".sdata")
s32 light_rot_x = 0;
DATA(0x8006321c, 0x4, ".sdata")
s32 light_rot_y = 0;

/* The module's initialized small data. */
DATA(0x80063220, 0x4, ".sdata")
s32 frames_per_draw = 0;
DATA(0x80063224, 0x4, ".sdata")
s32 mesh_fixed_depth = 0;
DATA(0x80063228, 0x4, ".sdata")
s32 round_count = 1;

/* The module's RECT initializer. */
SDATA(0x8006322c, 0x8)

/* Tentative definitions: ASPSX needs the size to address these $gp-relative.
 * An earlier object allocates them (docs/executable-linking.md). */
VsFighter *current_fighter;
s32 DAT_80063310;
u32 screen_start_frame;
s32 fight_banner;
s32 both_items_requested;
s32 round_phase;
s32 round_index;
s32 mesh_semi_trans;
s32 camera_speed;
s16 menu_sound_vab_id;
s32 mesh_mirror;
u32 round_timer;
s32 choice_slider;

/* Loads archive member `member` into `buf`, nonzero on success
 * (src/units/vs/cd_read.c). Declared without a prototype: the callers pass
 * the numbers as unmasked ints. */
int cd_read_member();

/* The packet buffers' size in words. */
#define PACKET_WORDS (0x20000 / 4)

/* The file's mesh model and its part headers. */
#define ANIM_MODEL(file) ((u8 *)(file) + (file)->model)
#define MODEL_PARTS(model) ((MeshHeader *)((model) + 12))

#include "../../versus/sound/xa.c"
#include "../../versus/gfx/tim.c"
#include "../../versus/core/system.c"
#include "../../versus/sound/sound.c"
#include "../../versus/core/main.c"
