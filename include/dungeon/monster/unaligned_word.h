#ifndef DUNGEON_MONSTER_UNALIGNED_WORD_H
#define DUNGEON_MONSTER_UNALIGNED_WORD_H

#include "common.h"

/* Both the encounter log and item drop copy one word without assuming word alignment. */
typedef struct {
    u32 value;
} __attribute__((packed)) Unaligned32;

#endif
