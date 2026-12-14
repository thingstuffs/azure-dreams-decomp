#ifndef ENGINE_GRAPHICS_SELECT_SPRITE_ENTRY_API_H
#define ENGINE_GRAPHICS_SELECT_SPRITE_ENTRY_API_H

#include "common.h"

struct S_80047784;
struct S_80047694;

void upload_entry_textures(struct S_80047694 *state);

void select_sprite_entry(void *, s16, s16);

struct SpriteFrameState;
void set_sprite_animation_frame(struct SpriteFrameState *obj, s16 frame_group, s16 frame_index, s32 slot_index);

#endif
