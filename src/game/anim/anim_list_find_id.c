/*
 * Shared by ST.EXE and VS.EXE: node list lookup by id.
 * The two images link byte-identical copies: ST.EXE compiles it as an object
 * of its own (st.anim_list_find_id), VS.EXE lists it in vs.anim_set.
 */
#include <kf/lib/address.h>
#include <kf/lib/types.h>
#include <sys/types.h>
#include <LIBGTE.H>
#include <game/anim/anim.h>

ADDRESS_AT("ST", 0x80034760, 0x4c)
ADDRESS_AT("VS", 0x80025670, 0x4c)
StAnimNode *anim_list_find_id(StAnimList *list, int id)
{
    StAnimNode *node = list->nodes;
    int i;

    for (i = 0; i < list->count; i++, node++) {
        if (id == node->part)
            break;
    }
    if (i == list->count)
        return NULL;
    return node;
}
