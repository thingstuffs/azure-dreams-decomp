#ifndef ENGINE_GRAPHICS_SPRITE_LIST_H
#define ENGINE_GRAPHICS_SPRITE_LIST_H

#include "common.h"
#include "shared/sprite_frame_state.h"

struct ObjectPosition;

s32 draw_linked_sprites(void *first_payload, struct ObjectPosition *first_coords, struct SpriteFrameState *first_record);
s32 draw_linked_sprites_clipped(u8 *first_data, struct ObjectPosition *position, SpriteFrameState *value_record);

void draw_lit_mesh(void *body, struct ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);

#endif
