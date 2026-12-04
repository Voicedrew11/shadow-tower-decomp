/*
 * StCdRequest.kind (game/cd/cd.h): what cd_request_queue was asked for, as the
 * request ring's callbacks (src/game/cd/cd_request.c, VS.EXE's ports) treat it.
 */
#ifndef ST_CD_REQUESTS_H
#define ST_CD_REQUESTS_H

#define CD_REQUEST_NONE 0      /* a free ring slot */
#define CD_REQUEST_READ 2      /* re-read until the checksum holds; done(dest), then retired */
#define CD_REQUEST_STREAM 3    /* cd_queue_stream_member: done(request) per run */
#define CD_REQUEST_READ_UNCHECKED 4 /* cd_queue_read_member_unchecked: done(request) */

/* StCdRequest.step: where the ring's callbacks are with a request. */
#define CD_STEP_SEEK 0
#define CD_STEP_READ 1
#define CD_STEP_DONE 2

#endif
