/*
 * Memory helpers: word and halfword copies and the malloc wrappers. Retail
 * opens the object with loading_screen_step, the loading display's frame step,
 * which stays here (too small to split off, plan 3.5).
 * VS.EXE object vs.memory.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <kf/lib/memory_layout.h>
#include <sys/types.h>
#include <MALLOC.H>
#include <LIBETC.H>
#include <LIBCD.H>
#include <game/cd/cd.h>
#include <versus/core/data.h>
#include <game/ui/loading_screen.h>

ADDRESS(0x8002e5e4, 0x4c)
void loading_screen_step(void)
{
    if (vs_gfx_state.loading_screen_active) {
        gfx_begin_frame();
        gfx_end_frame();
    }
}

/* Returns the end of the source. */
ADDRESS(0x8002e630, 0x30)
void *copy_words(void *dst, void *src, int count)
{
    u32 *to = dst;
    u32 *from = src;
    int left;

    while ((left = count, count = count - 1, left))
        *to++ = *from++;
    return from;
}

ADDRESS(0x8002e660, 0x30)
u16 *copy_halfwords(u16 *dst, u16 *src, int count)
{
    int left;

    while ((left = count, count = count - 1, left))
        *dst++ = *src++;
    return src;
}

/* The C library's malloc, or NULL when the result is not in main RAM
 * (ST.EXE's copy calls malloc3). */
ADDRESS(0x8002e690, 0x44)
void *mem_alloc_checked(u32 size)
{
    u8 *p = (u8 *)malloc(size);

    if ((u32)(p - (u8 *)KF_KSEG0_BASE) > KF_MAIN_RAM_BYTES - 1)
        return NULL;
    return p;
}

ADDRESS(0x8002e6d4, 0x28)
void *mem_alloc(u32 size)
{
    return mem_alloc_checked((size + 7) & ~7);
}

/* free3 of a non-NULL pointer (the shape of LIBSN's _OP_DELE, as in ST.EXE). */
ADDRESS(0x8002e6fc, 0x24)
void mem_free(void *p)
{
    if (p != NULL)
        free3(p);
}
