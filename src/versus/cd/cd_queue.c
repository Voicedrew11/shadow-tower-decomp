/*
 * The CD read-request ring: the frame wait, the read, ready and sync
 * callbacks, waiting for the drive and for a free request, queueing a request
 * and locating an archive member. Uses CD_STEP_SEEK..CD_STEP_DONE from
 * <game/cd/cd_requests.h>.
 * VS.EXE object vs.cd_queue.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBETC.H>
#include <LIBCD.H>
#include <game/cd/cd.h>
#include <game/cd/cd_requests.h>
#include <versus/core/data.h>
#include <versus/cd/cd.h>

/* The frame wait (ST.EXE's cd_wait_frame also steps sound, images and the
 * loading display). */
ADDRESS(0x8001cb34, 0x28)
void cd_wait_frame(void) {
    DrawSync(0);
    VSync(0);
}

ADDRESS(0x8001cb5c, 0xbc)
void cd_request_read_callback(u_char status, u_char *result) {
    StCdRequest *request = vs_cd_state.current;
    u_char param[8]; /* unused */

    (void)result;
    if (status == CdlComplete) {
        switch (request->kind) {
        case CD_REQUEST_NONE:
            break;
        case CD_REQUEST_READ:
        case CD_REQUEST_STREAM:
        case CD_REQUEST_READ_UNCHECKED:
            request->sectors_left = 0;
            CdReadCallback(0);
            request->step = CD_STEP_DONE;
            break;
        }
    } else if (status == CdlDiskError) {
        switch (request->kind) {
        case CD_REQUEST_NONE:
            break;
        case CD_REQUEST_READ:
        case CD_REQUEST_STREAM:
        case CD_REQUEST_READ_UNCHECKED:
            request->sectors_left = -1;
            CdReadCallback(0);
            request->step = CD_STEP_DONE;
            break;
        }
    }
}

/* CdReadyCallback of a read: copies each sector's data into the request,
 * then ends the read with CdlNop polling. */
ADDRESS(0x8001cc18, 0x148)
void cd_queue_ready_callback(u_char status, u_char *result) {
    StCdRequest *request = vs_cd_state.current;
    u_char param[8]; /* unused */
    u_long rest[70];

    (void)result;
    if (status == CdlDataReady) {
        switch (request->kind) {
        case CD_REQUEST_NONE:
            break;
        case CD_REQUEST_READ:
        case CD_REQUEST_STREAM:
        case CD_REQUEST_READ_UNCHECKED:
            while (CdGetSector(request->read_cursor, 3) == 0)
                ;

            while (CdGetSector(request->read_cursor, 512) == 0)
                ;

            request->read_cursor += CD_SECTOR_SIZE;
            while (CdGetSector(rest, 70) == 0)
                ;

            if (--request->sectors_left == 0) {
                CdReadyCallback(0);
                request->step = CD_STEP_DONE;
                while (CdControlF(CdlNop, 0) == 0)
                    ;
            }

            break;
        }
    } else if (status == CdlDiskError) {
        switch (request->kind) {
        case CD_REQUEST_NONE:
            break;
        case CD_REQUEST_READ:
        case CD_REQUEST_STREAM:
        case CD_REQUEST_READ_UNCHECKED:
            request->sectors_left = -1;
            CdReadyCallback(0);
            request->step = CD_STEP_DONE;
            while (CdControlF(CdlNop, 0) == 0)
                ;

            break;
        }
    }
}

/* CdSyncCallback of the request ring: seek, read, check, finish. */
ADDRESS(0x8001cd60, 0x22c)
void cd_queue_sync_callback(u_char status, u_char *result) {
    StCdRequest *request = vs_cd_state.current;

    (void)result;
    if (status == CdlComplete) {
        switch (request->kind) {
        case CD_REQUEST_NONE:
            break;
        case CD_REQUEST_READ:
        case CD_REQUEST_STREAM:
        case CD_REQUEST_READ_UNCHECKED:
            switch (request->step) {
            case CD_STEP_SEEK:
                request->read_loc = request->loc;
                request->step = CD_STEP_READ;
                request->sectors_left = request->sectors;
                request->read_cursor = request->dest;
                CdReadyCallback(cd_queue_ready_callback);
                CdSyncCallback(cd_queue_sync_callback);
                while (CdControlF(CdlReadN, 0) == 0)
                    ;

                break;
            case CD_STEP_READ:
                break;
            case CD_STEP_DONE:
                if (request->kind == CD_REQUEST_READ) {
                    if (request->sectors_left != 0) {
                        request->step = CD_STEP_SEEK;
                        while (CdControl(CdlSeekL, (u_char *)&request->loc, 0) == 0)
                            ;
                    } else if (cd_checksum_mismatch(request->dest, request->sectors) != 0) {
                        request->step = CD_STEP_SEEK;
                        while (CdControl(CdlSeekL, (u_char *)&request->loc, 0) == 0)
                            ;
                    } else {
                        if (request->done != NULL) {
                            ((void (*)(u8 *))request->done)(request->dest);
                        }

                        cd_request_retire(request);
                    }
                } else if (request->done != NULL) {
                    ((void (*)(StCdRequest *))request->done)(request);
                }

                break;
            }

            break;
        }
    } else if (status == CdlAcknowledge) {
        /* Reads the volatile state (retail keeps the load) and acts on no value. */
        switch (request->kind) {}
    } else if (status == CdlDiskError) {
        switch (request->kind) {
        case CD_REQUEST_NONE:
            break;
        case CD_REQUEST_READ:
        case CD_REQUEST_STREAM:
        case CD_REQUEST_READ_UNCHECKED:
            request->step = CD_STEP_SEEK;
            while (CdControl(CdlSeekL, (u_char *)&request->loc, 0) == 0)
                ;

            break;
        }
    }
}

/* Waits until the request ring is empty. */
ADDRESS(0x8001cf8c, 0x58)
void cd_wait_idle(void) {
    while (vs_cd_state.current != vs_cd_state.next_free ||
            vs_cd_state.current->kind != CD_REQUEST_NONE) {
        cd_wait_frame();
    }
}

ADDRESS(0x8001cfe4, 0x4c)
void cd_request_wait_free(StCdRequest *request) {
    while (request->kind) {
        cd_wait_frame();
    }
}

ADDRESS(0x8001d030, 0x104)
StCdRequest *cd_request_queue(int kind, CdlLOC *loc, u32 size, u8 *dest, StCdDone done) {
    StCdRequest *req = vs_cd_state.next_free;

    cd_request_wait_free(req);
    req->kind = kind;
    req->step = CD_STEP_SEEK;
    req->loc = *loc;
    req->dest = dest;
    req->sectors = (size + 2047) >> 11;
    req->done = done;
    if (++vs_cd_state.next_free == &vs_cd_state.requests[VS_CD_REQUESTS]) {
        vs_cd_state.next_free = vs_cd_state.requests;
    }

    if (vs_cd_state.current == req) {
        CdReadyCallback(0);
        CdSyncCallback(cd_queue_sync_callback);
        while (!CdControl(CdlSeekL, (u_char *)loc, 0))
            ;
    }

    return req;
}

ADDRESS(0x8001d134, 0x84)
int cd_archive_member_locate(int archive, int member, CdlLOC *loc) {
    VsArchive *a = &vs_cd_state.archives[archive];
    u16 start = a->sectors[member];

    if (loc) {
        cd_loc_add_sectors(&a->file.pos, start, loc);
    }

    return (a->sectors[member + 1] - start) << 11;
}
