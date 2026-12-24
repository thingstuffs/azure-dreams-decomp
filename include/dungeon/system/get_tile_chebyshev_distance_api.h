#ifndef DUNGEON_SYSTEM_GET_TILE_CHEBYSHEV_DISTANCE_API_H
#define DUNGEON_SYSTEM_GET_TILE_CHEBYSHEV_DISTANCE_API_H

#include "common.h"

struct SpriteFrameState;
s16 get_tile_chebyshev_distance(struct SpriteFrameState *start_sprite, struct SpriteFrameState *end_sprite);

#endif
