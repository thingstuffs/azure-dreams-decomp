#ifndef DUNGEON_MONSTER_DIRECTION_OFFSET_H
#define DUNGEON_MONSTER_DIRECTION_OFFSET_H

#include "common.h"
#include "shared/vector.h"

/* One facing's offset pair: signed x, unsigned y.  Monster tables hold eight, selected by facing. */
typedef struct { s16 x; u16 y; } Resource10DirectionOffset;

/* Each update copies eight facing offsets together. Tile steps use two
 * signed components, while sprite offsets retain an unsigned Y. */
typedef struct EffectDirectionOffsets {
    SignedPair16 entries[8];
} EffectDirectionOffsets;

typedef struct DirectionOffsetTable {
    Resource10DirectionOffset entries[8];
} DirectionOffsetTable;

/* Unaligned copies in the Ghosh and Noise effects. */
typedef struct {
    Resource10DirectionOffset pair[8];
} __attribute__((packed)) PackedDirectionOffsets;

#endif
