/*
 * VS.EXE: an empty function, the CD queue's busy test and a still picture
 * loaded by a CD read whose completion callback uploads it (WIP module).
 * -G8: the picture position words at 0x80063304/0x80063308 are stored
 * through ASPSX's $at expansion of a symbolic store.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <psyq/kernel.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <LIBCD.H>
#include <versus/core/data.h>
#include <versus/core/buffer.h>
#include <versus/gfx/gfx.h>

/* Empty; nothing in VS.EXE calls it (no ST.EXE twin before cd_queue_busy). */
ADDRESS(0x8001ca10, 0x8)
void tim_load_async_nop(void) {}

/* Nonzero while the CD request queue holds or runs a request. */
ADDRESS(0x8001ca18, 0x5c)
int cd_queue_busy(void) {
    u8 busy;

    EnterCriticalSection();
    busy = 1;
    if (vs_cd_state.current == vs_cd_state.next_free) {
        busy = vs_cd_state.current->kind != CD_REQUEST_NONE;
    }

    ExitCriticalSection();

    return busy;
}

/* The picture read's completion callback: uploads the TIM images from the
 * read buffer to the saved position. */
ADDRESS(0x8001ca74, 0x4c)
void tim_load_member_done(void) {
    DVECTOR pos;

    pos.vx = tim_load_member_x;
    pos.vy = tim_load_member_y;
    tim_load_images_at((u_long *)&shared_buffer, &pos, NULL);
    DrawSync(0);
}

/* Queues the read of archive member `member` into the read buffer, to be
 * uploaded at (x, y) when it completes. */
ADDRESS(0x8001cac0, 0x74)
void tim_load_member_async(int archive_arg, int member_arg, s32 x, s32 y) {
    u16 archive = archive_arg;
    u16 member = member_arg;
    CdlLOC loc;
    int size;

    size = cd_archive_member_locate(archive, member, &loc);
    tim_load_member_x = x;
    tim_load_member_y = y;
    cd_request_queue(CD_REQUEST_READ, &loc, size, (u8 *)&shared_buffer, tim_load_member_done);
}
