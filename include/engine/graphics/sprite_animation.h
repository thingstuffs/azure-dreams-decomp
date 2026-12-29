#ifndef ENGINE_GRAPHICS_SPRITE_ANIMATION_H
#define ENGINE_GRAPHICS_SPRITE_ANIMATION_H

#include "common.h"
#include "shared/sprite_source.h"

/* One caller passes a DungeonFloorObjectPosition: only frame_entry, frame_index, frame_ticks, source and flags stand at
 * the same offsets in both records. */
struct SpriteFrameState;
void advance_sprite_animation_and_textures(struct SpriteFrameState *sprite);

#endif
