/*
 * ST.EXE CD state block at 0x80088200 (bss) and the CD functions that use
 * it: the frame wait, vsync counters and read-request ring callbacks
 * (src/game/cd/cd_request.c), CD position helpers (src/game/cd/cd_wait.c), and the request
 * queue and archive file readers (src/game/cd/cd_file.c). Field names stay
 * address-derived until their behaviour is proven.
 */
#ifndef ST_CD_H
#define ST_CD_H

#include <kf/lib/types.h>
#include <kf/lib/offsetof.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBCD.H>
#include <game/cd/archives.h>
#include <game/cd/cd_requests.h>

#define ST_CD_REQUESTS 48
/* Archive table slots: the 0x24 bytes after the nine tables ST opens are
 * three more 12-byte tables that nothing touches, ending at loading_file,
 * as VS.EXE's port of this block has 12 (VS_ARCHIVES, versus/core/data.h). */
#define ST_ARCHIVES 12
/* One CD-ROM data sector (mode 2 form 1), the read cursor's step. */
#define CD_SECTOR_SIZE 2048

/* A request's completion callback. The request calls it with the
 * destination buffer when a checked read (kind 2) completes, else with the
 * request itself, and many callbacks take nothing, so the request stores it
 * as this code pointer and each call casts it to the shape it makes. */
typedef void (*StCdDone)(void);

/* The request's eight-byte image/bank payload. */
struct StSoundBuf;

typedef struct StCdBankPayload {
    s16 slot;
    s16 member;
    struct StSoundBuf *buffer;
} StCdBankPayload;

typedef union StCdPayload {
    RECT image;
    StCdBankPayload bank;
} StCdPayload;

KF_LAYOUT(StCdRectSize, sizeof(RECT) == 8);
KF_RETAIL_LAYOUT(StCdBankPayloadSize, sizeof(StCdBankPayload) == 8);
KF_RETAIL_LAYOUT(StCdPayloadSize, sizeof(StCdPayload) == 8);
KF_LAYOUT(StCdPayloadImageAt0, offsetof(StCdPayload, image) == 0);
KF_LAYOUT(StCdPayloadBankAt0, offsetof(StCdPayload, bank) == 0);
KF_LAYOUT(StCdBankSlotAt0, offsetof(StCdBankPayload, slot) == 0);
KF_LAYOUT(StCdBankMemberAt2, offsetof(StCdBankPayload, member) == 2);
KF_RETAIL_LAYOUT(StCdBankBufferAt4, offsetof(StCdBankPayload, buffer) == 4);
KF_LAYOUT(StCdBankSlotWidth, sizeof(((StCdBankPayload *)0)->slot) == 2);
KF_LAYOUT(StCdBankMemberWidth, sizeof(((StCdBankPayload *)0)->member) == 2);
KF_RETAIL_LAYOUT(StCdBankBufferWidth, sizeof(((StCdBankPayload *)0)->buffer) == 4);

/* One 0x34-byte entry of the CD read-request ring. */
typedef struct {
    volatile u8 kind; /* request kind, 0 when free; switch reads keep a separate zero-extension */
    volatile u8 step;
    u8 unk2[2];
    StCdPayload payload; /* 0x04..0x0b: image rectangle or bank arguments */
    s16 stream_sectors;
    s16 stream_left;
    volatile u8 status; /* completion state the callbacks set; stores keep their own slot */
    volatile u8
            bank_step; /* bank requests (src/game/sound/sound.c): load step; stores keep their own slot */
    u8 unk12[2];
    CdlLOC read_loc; /* copied from loc as a read starts */
    CdlLOC loc;
    u8 *read_cursor; /* CdGetSector destination, advanced 2048 per sector */
    u8 *dest; /* destination queued by cd_request_queue; copied to read_cursor as a read starts */
    s32 sectors_left;
    s32 sectors; /* sector count */
    /* 0x2c: completion callback, set only by the request builder (ST
     * cd_request_queue, VS cd_request_queue) from its argument; called with the
     * destination (dest) when a checked read (kind 2) completes, else
     * with the request. Its value sources: config/retail/indirect_pointers.tsv
     * (StCdRequest.done). */
    StCdDone done;
    s32 unk30;
} StCdRequest;

KF_RETAIL_LAYOUT(StCdRequestSize, sizeof(StCdRequest) == 0x34);
KF_LAYOUT(StCdRequestKindAt0x0, offsetof(StCdRequest, kind) == 0x0);
KF_LAYOUT(StCdRequestStepAt0x1, offsetof(StCdRequest, step) == 0x1);
KF_LAYOUT(StCdRequestUnk2At0x2, offsetof(StCdRequest, unk2) == 0x2);
KF_RETAIL_LAYOUT(StCdRequestPayloadAt0x4, offsetof(StCdRequest, payload) == 0x4);
KF_RETAIL_LAYOUT(StCdRequestStreamSectorsAt0xC, offsetof(StCdRequest, stream_sectors) == 0xc);
KF_RETAIL_LAYOUT(StCdRequestStreamLeftAt0xE, offsetof(StCdRequest, stream_left) == 0xe);
KF_RETAIL_LAYOUT(StCdRequestStatusAt0x10, offsetof(StCdRequest, status) == 0x10);
KF_RETAIL_LAYOUT(StCdRequestBankStepAt0x11, offsetof(StCdRequest, bank_step) == 0x11);
KF_RETAIL_LAYOUT(StCdRequestUnk12At0x12, offsetof(StCdRequest, unk12) == 0x12);
KF_RETAIL_LAYOUT(StCdRequestReadLocAt0x14, offsetof(StCdRequest, read_loc) == 0x14);
KF_RETAIL_LAYOUT(StCdRequestLocAt0x18, offsetof(StCdRequest, loc) == 0x18);
KF_RETAIL_LAYOUT(StCdRequestReadCursorAt0x1C, offsetof(StCdRequest, read_cursor) == 0x1c);
KF_RETAIL_LAYOUT(StCdRequestDestAt0x20, offsetof(StCdRequest, dest) == 0x20);
KF_RETAIL_LAYOUT(StCdRequestSectorsLeftAt0x24, offsetof(StCdRequest, sectors_left) == 0x24);
KF_RETAIL_LAYOUT(StCdRequestSectorsAt0x28, offsetof(StCdRequest, sectors) == 0x28);
KF_RETAIL_LAYOUT(StCdRequestDoneAt0x2C, offsetof(StCdRequest, done) == 0x2c);
KF_RETAIL_LAYOUT(StCdRequestUnk30At0x30, offsetof(StCdRequest, unk30) == 0x30);

/* A file's CD position and byte size (CdlFILE's first two fields). */
typedef struct {
    CdlLOC pos;
    u_long size;
} StFileExtent;

/*
 * One 12-byte archive table: a start-sector table (one u16 per member plus
 * the end sector) and the archive file's extent.
 */
typedef struct {
    u16 *sectors;
    StFileExtent file;
} StArchive;

/*
 * The CD state block: the root counter 3 event (+0), vsync tick words
 * (+0x4..+0x10), the request ring and its two pointers, and the archive
 * tables, and the loading screen file at +0xa6c. WIP extent ends with it.
 */
typedef struct {
    s32 vsync_event;
    u32 vsync_count;
    u32 rate_vsync;
    s32 pending_ticks;
    s32 seconds;
    StCdRequest requests[ST_CD_REQUESTS];
    StCdRequest *next_free;
    StCdRequest *current;
    /* 0x9dc: the archives game_load_common_data opens: 0 MO, 1 FDAT, 2 CHR0\M00,
     * 3 STAT (menu_equip_info_run seeks to member 1), 4 CRT, 5 ITEM, 6 ICON,
     * 7 EQUIP, 8 TALKMSG; 9..11 are never opened */
    StArchive archives[ST_ARCHIVES];
    CdlFILE loading_file; /* \LOAD02.TIM;1, searched by loading_screen_find_file, read by loading_screen_show */
    u_long *load_cursor; /* 0xa84: load cursor into cd_file_buffer, which follows this block (st.menu) */
} StCdState;

KF_RETAIL_LAYOUT(StCdRequestRingStride, sizeof(((StCdState *)0)->requests[0]) == 0x34);
KF_RETAIL_LAYOUT(StCdRequestRingCount, sizeof(((StCdState *)0)->requests) == 48 * 0x34);
KF_RETAIL_LAYOUT(StCdRequestRingAt0x14, offsetof(StCdState, requests) == 0x14);
KF_RETAIL_LAYOUT(StCdFreeAt0x9d4, offsetof(StCdState, next_free) == 0x9d4);
KF_RETAIL_LAYOUT(StCdCurrentAt0x9d8, offsetof(StCdState, current) == 0x9d8);
KF_RETAIL_LAYOUT(StCdArchivesAt0x9dc, offsetof(StCdState, archives) == 0x9dc);
KF_RETAIL_LAYOUT(StCdArchivesSize, sizeof(((StCdState *)0)->archives) == 12 * 12);
KF_RETAIL_LAYOUT(StCdLoadingFileAt0xa6c, offsetof(StCdState, loading_file) == 0xa6c);

extern StCdState cd_state;

/* src/game/cd/cd_request.c */
void cd_wait_frame(void);
void vsync_wait_tick(void);
void vsync_handler(void);
void cd_request_read_callback(u_char status, u_char *result);
void cd_request_ready_callback(u_char status, u_char *result);
void cd_request_sync_callback(u_char status, u_char *result);
void cd_request_retire(StCdRequest *request);
int bcd_to_int(u8 bcd);
int int_to_bcd(u8 value);
u32 cd_loc_to_sector(CdlLOC *pos);
void cd_sector_to_loc(volatile CdlLOC *pos, u32 sector);
/* src/game/cd/cd_wait.c */
void cd_loc_add_sectors(CdlLOC *pos, int offset, CdlLOC *out);
void cd_wait_idle(void);
void cd_request_wait_free(StCdRequest *request);
/* src/game/cd/cd_file.c */
int cd_checksum_mismatch(void *data, int sectors);
StCdRequest *cd_request_queue(int kind, CdlLOC *loc, u32 size, u8 *dest, StCdDone done);
int cd_archive_member_locate(int archive, int member, CdlLOC *loc);
void cd_queue_read_member(int archive, int member, u8 *dest, StCdDone done);
void cd_queue_read_member_unchecked(int archive, int member, u8 *dest, StCdDone done);
void cd_queue_stream_member(int archive, int member, u8 *dest, StCdDone done);
int cd_archive_member_size(u16 archive, u16 member);
void cd_read_sectors(CdlLOC *loc, u_long *buf, int sectors);
void cd_read_file_extent(u_long *buf, StFileExtent *file, u32 size);

/* VS.EXE's callers declare their own cd_read_member with int or no
 * parameters; VS units define VS_EXE. */
#ifndef VS_EXE
int cd_read_member(u16 archive, u16 member, u_long *buf);
#endif

u_long *load_st_file_alloc(char *name);
int load_st_file(u_long *buf, char *name, u32 size);
void cd_stop_drive(void);
void cd_archive_open(u16 archive, char *name);
void cd_init(void);
void cd_shutdown(void);
void frame_rate_update(void);
void fade_reset(void);
/* src/game/cd/image_stream.c */
void image_stream_queue(int archive, int member, StCdDone done);
void image_stream_next_run(StCdRequest *request);
void image_stream_update(void);
#endif
