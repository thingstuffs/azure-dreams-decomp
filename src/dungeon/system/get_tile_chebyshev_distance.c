#include "common.h"
#include "shared/sprite_frame_state.h"
#include "dungeon.h"



/* Returns the Chebyshev distance between two record positions. */
s32 get_tile_chebyshev_distance(SpriteFrameState *start_sprite, SpriteFrameState *end_sprite) {
    return get_byte_coordinate_chebyshev_distance(start_sprite->tile_x, start_sprite->tile_y, end_sprite->tile_x, end_sprite->tile_y);
}
