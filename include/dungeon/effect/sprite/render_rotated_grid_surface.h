#include "dungeon/effect/particle/vertex_transform.h"
#include "sdk/libgte.h"
#ifndef DUNGEON_OVL_7E67B800_H
#define DUNGEON_OVL_7E67B800_H
struct SpriteFrameState;
struct ObjectPosition;
#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "dungeon/effect/sprite.h"
/* Index of the position-th entry counted back from the end; position starts at 1. */
static __inline__ s32 from_end(s32 length, s32 position)
{
    return length - position;
}

/* Build a textured quad grid for each object in the linked list. */


s32 render_rotated_grid_surface(DirectionalGridEffectBody *body, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
#endif
