#ifndef DUNGEON_LEVEL_FLOOR_OBJECT_POSITIONS_H
#define DUNGEON_LEVEL_FLOOR_OBJECT_POSITIONS_H

#include "common.h"
#include "shared/dungeon_item_entries.h"

struct ObjectNodeHeader;

/* DungeonFloorObjectPosition.flags, beside SPRITE_ANIM_PAUSED: the picture is animated, but paused until the trap goes
 * off */
#define FLOOR_OBJECT_ANIMATED 0x40
#define FLOOR_OBJECT_LIES_FLAT 0x100 /* drawn in the plane of the floor, not turned to the camera */

/* Position and sprite state for a floor object. Each slot has a matching
 * floor_objects entry. The attached node is cleared when the slot is freed. */
typedef struct DungeonFloorObjectPosition {
    void *frame_entry; /* this member, the next two, sprite_source and flags stand where SpriteFrameState has them: the frame step takes both */
    s8 frame_index;
    s8 frame_ticks;
    u8 x;
    u8 y;
    struct SpritePartTexture *sprite_source; /* 0: nothing is drawn */
    struct ObjectNodeHeader *attached_node;
    s16 height;
    s16 ground_height;
    u16 flags; /* FLOOR_OBJECT_ bits and SPRITE_ANIM_PAUSED */
    u8 pad_16[2];
} DungeonFloorObjectPosition;

extern DungeonFloorObjectPosition dungeon_floor_object_positions[FLOOR_OBJECT_COUNT];

#endif
