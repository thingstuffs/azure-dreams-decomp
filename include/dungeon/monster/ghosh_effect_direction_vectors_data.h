#ifndef DUNGEON_MONSTER_GHOSH_EFFECT_DIRECTION_VECTORS_DATA_H
#define DUNGEON_MONSTER_GHOSH_EFFECT_DIRECTION_VECTORS_DATA_H

#include "dungeon/monster/direction_offset.h"

/* Eight 4-byte direction pairs copied from the Ghosh overlay table. */
typedef struct {
    Resource10DirectionOffset pair[8];
} __attribute__((packed)) GhoshEffectDirectionTable;

extern GhoshEffectDirectionTable ghosh_effect_direction_vectors;

#endif
