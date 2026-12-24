#ifndef DUNGEON_MONSTER_DIRECTION_OFFSET_H
#define DUNGEON_MONSTER_DIRECTION_OFFSET_H

#include "common.h"
#include "shared/vector.h"

/* Eight offsets selected by facing, copied together. */
typedef struct EffectDirectionOffsets {
    SignedPair16 entries[8];
} EffectDirectionOffsets;

/* Unaligned copies in the Ghosh and Noise effects. */
typedef struct {
    SignedPair16 pair[8];
} __attribute__((packed)) PackedDirectionOffsets;

#endif
