#ifndef TOWN_PLAYER_FALLBACK_HANDLER_POSITION_G00541_H
#define TOWN_PLAYER_FALLBACK_HANDLER_POSITION_G00541_H

#include "town/player/record.h"
/* shared declarations for fallback handler position. */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
struct SpriteFrameState;
#include "shared/vector.h"
#include "sdk/libgte.h"

extern void *fallback_position_action_callbacks[];
extern void *fallback_position_sub_callbacks[];
extern IntVector3 town_fallback_origin;

/* The published box at 0x800D0AFC has three coordinates followed by
 * three extents, initialized to 0x400000 on each axis. */
typedef struct TownOverlapBox {
    s32 x, y, z;
    s32 extent_x, extent_y, extent_z;
} TownOverlapBox;

extern TownOverlapBox computed_position;
extern TownOverlapBox *town_overlap_origin;

/* Functions defined in this file. */
void dispatch_fallback_position(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);
void clear_town_overlap_origin(void);
void compute_fallback_position_offset(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite);
void *lookup_entry_by_byte_index(struct SpriteFrameState *sprite, u8 *direction_frames, s32 index);
void *get_nested_table_entry_data(SpriteFrameState *sprite, s32 row_index, s32 entry_index, s32 unused);

#endif
