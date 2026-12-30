#ifndef ENGINE_GRAPHICS_SPRITE_LIST_H
#define ENGINE_GRAPHICS_SPRITE_LIST_H

#include "common.h"
#include "shared/sprite_frame_state.h"

struct ObjectPosition;

s32 draw_linked_sprites(void *first_payload, struct ObjectPosition *first_coords, struct SpriteFrameState *sprite);
s32 draw_linked_sprites_clipped(void *first_body, struct ObjectPosition *position, SpriteFrameState *sprite);
s32 project_and_draw_sprite_node_chain(void *first_data, struct ObjectPosition *first_coords,
                                       struct SpriteFrameState *sprite);

void draw_lit_mesh(void *unused, struct ObjectPosition *position, LitMeshSprite *mesh, s16 depth_bias);

#endif
