#ifndef ENGINE_GRAPHICS_SPRITE_ANIMATION_H
#define ENGINE_GRAPHICS_SPRITE_ANIMATION_H

#include "common.h"
#include "shared/sprite_source.h"

/* One caller passes a DungeonFloorObjectPosition: the trap on a floor tile has only the first 0x18 bytes of a
 * SpriteFrameState. */
struct SpriteFrameState;
void advance_sprite_animation_and_textures(struct SpriteFrameState *sprite);

#endif
