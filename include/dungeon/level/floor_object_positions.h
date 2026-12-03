#ifndef DUNGEON_LEVEL_FLOOR_OBJECT_POSITIONS_H
#define DUNGEON_LEVEL_FLOOR_OBJECT_POSITIONS_H

#include "common.h"

struct ObjectNodeHeader;

/* Position and sprite state for a floor object. Each slot has a matching
 * floor_objects entry. The attached node is cleared when the slot is freed. */
typedef struct DungeonFloorObjectPosition {
    u8 pad_00[6];
    u8 x;
    u8 y;
    u32 sprite_source_word;
    struct ObjectNodeHeader *attached_node;
    s16 height;
    s16 ground_height;
    u16 flags;
    u8 pad_16[2];
} DungeonFloorObjectPosition;

extern DungeonFloorObjectPosition dungeon_floor_object_positions[32];

#endif
