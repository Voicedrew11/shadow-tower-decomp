#ifndef KF_COUNTOF_H
#define KF_COUNTOF_H

#include <kf/lib/types.h>

/* Element count of a true array. Cast to int: an unsigned count would turn
 * `i < ARRAY_COUNT(a)` into an unsigned compare (sltu/sltiu instead of
 * slt/slti) and a division by it into an unsigned one. */
#define ARRAY_COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* Size of an object or type in 32-bit words: copy_words/fill_words counts,
 * and the primitive counts of word-pointer differences (signed, see above). */
#define WORD_COUNT(x) ((int)(sizeof(x) / sizeof(u32)))

#endif
