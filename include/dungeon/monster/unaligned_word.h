#ifndef DUNGEON_MONSTER_UNALIGNED_WORD_H
#define DUNGEON_MONSTER_UNALIGNED_WORD_H

#include "common.h"

/* The script starts with four bytes copied together without assuming word alignment. */
typedef struct {
    u8 bytes[4];
} __attribute__((packed)) Unaligned32;

#endif
