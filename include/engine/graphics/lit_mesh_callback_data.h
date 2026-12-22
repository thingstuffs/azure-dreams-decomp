#ifndef ENGINE_GRAPHICS_LIT_MESH_CALLBACK_DATA_H
#define ENGINE_GRAPHICS_LIT_MESH_CALLBACK_DATA_H

#include "common.h"

s32 lit_mesh_renderer_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
s32 clipped_sprite_renderer_address(u8 *first_data, struct ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
