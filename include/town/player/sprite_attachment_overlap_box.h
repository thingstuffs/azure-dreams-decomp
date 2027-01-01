#ifndef TOWN_PLAYER_SPRITE_ATTACHMENT_OVERLAP_BOX_H
#define TOWN_PLAYER_SPRITE_ATTACHMENT_OVERLAP_BOX_H

#include "town/player/record.h"
/* The action and sub-action tables determine when the player's sprite attachment supplies an overlap box. */

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
struct SpriteFrameState;
#include "shared/vector.h"
#include "sdk/libgte.h"

extern void (*fallback_position_action_callbacks[])();
extern void (*fallback_position_sub_callbacks[])();
extern IntVector3 town_fallback_origin;

/* The published box at 0x800D0AFC has three coordinates followed by
 * three extents, initialized to 0x400000 on each axis. */
typedef struct TownOverlapBox {
    s32 x, y, z;
    s32 extent_x, extent_y, extent_z;
} TownOverlapBox;

extern TownOverlapBox attachment_overlap_box;
extern TownOverlapBox *active_attachment_box;

void update_overlap_origin_for_player_action(TownPlayerRecord *player, ObjectPosition *position,
                                             SpriteFrameState *sprite);
void clear_town_overlap_origin(void);
void set_overlap_origin_from_sprite_attachment(TownPlayerRecord *player, ObjectPosition *position,
                                               SpriteFrameState *sprite);
struct SpritePartCommand *get_direction_frame_commands(struct SpriteFrameState *sprite, u8 *direction_frames,
                                                       s32 index);
struct SpritePartCommand *get_sprite_frame_commands(SpriteFrameState *sprite, s32 row_index, s32 entry_index,
                                                    s32 unused);

#endif
