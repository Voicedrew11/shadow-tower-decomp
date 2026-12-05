#ifndef GAME_CREATURE_TYPES_LOAD_H
#define GAME_CREATURE_TYPES_LOAD_H

/*
 * Loads the 16 creature type records and their script data from an area
 * file's block (area_load_update): the block is copied over
 * vis_table_a.types and vis_table_a.script_data as they lie in memory, then
 * the records' script offsets become pointers. The block's layout is the
 * PS1's (32-bit pointers): a port whose CreatureType is laid out otherwise
 * supplies its own copy of this header (searched before include/), as with
 * kf/lib/memory_layout.h.
 */
#define CREATURE_TYPES_LOAD(src)                \
    copy_words(vis_table_a.types, (src), 2816); \
    creature_types_link_scripts()

#endif
