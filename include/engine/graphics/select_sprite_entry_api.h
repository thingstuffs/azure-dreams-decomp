#ifndef ENGINE_GRAPHICS_SELECT_SPRITE_ENTRY_API_H
#define ENGINE_GRAPHICS_SELECT_SPRITE_ENTRY_API_H

#include "common.h"

struct SpriteFrameState;

void upload_entry_textures(struct SpriteFrameState *sprite);

void select_sprite_entry(struct SpriteFrameState *, s16, s16);

void set_sprite_animation_frame(struct SpriteFrameState *sprite, s16 frame_group, s16 frame_index, s32 slot_index);

#endif
