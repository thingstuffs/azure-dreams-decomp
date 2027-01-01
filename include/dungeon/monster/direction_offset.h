#ifndef DUNGEON_MONSTER_DIRECTION_OFFSET_H
#define DUNGEON_MONSTER_DIRECTION_OFFSET_H

#include "common.h"
#include "shared/vector.h"

/* Eight offsets selected by facing, copied together. */
typedef struct EffectDirectionOffsets {
    SignedPair16 entries[8];
} EffectDirectionOffsets;

/* Direction offsets as a packed type, so that a copy is read unaligned; used by Ghosh and Beldo effects and by
 * move_actor_beside_player. */
typedef struct {
    EffectDirectionOffsets table;
} __attribute__((packed)) PackedDirectionOffsets;

#endif
