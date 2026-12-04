/*
 * The indexed lookup in a count-prefixed list with skips (VS's own).
 * VS.EXE object vs.skip_list, after the shared vertices.c and
 * vertex_list.c.
 */
#include <kf/lib/address.h>
#include <kf/lib/null.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <game/core/memory.h>
#include <game/core/scratch.h>
#include <game/anim/anim.h>
#include <versus/core/data.h>
#include <versus/anim/anim.h>

/*
 * The entry `index` of a count-prefixed list of three-halfword entries,
 * where an entry -32768 followed by a halfword skips that many indices;
 * NULL when the index is skipped or past the end.
 */
ADDRESS(0x80027eb4, 0x7c)
short *skip_list_entry(short *list, int index)
{
    int i = 0;
    int count = *list++;

    while (count--) {
        if (*list == -32768) {
            list++;
            i += *list++;
            if (index < i)
                return NULL;
        } else {
            if (i == index)
                return list;
            i++;
            list += 3;
        }
    }
    return NULL;
}
