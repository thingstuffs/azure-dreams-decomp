/* Measure the Chebyshev distance between two sprites' tiles. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libc.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
static s16 get_byte_coordinate_chebyshev_distance(s32 start_x, s32 start_y, s32 end_x, s32 end_y);

/* Returns the larger absolute difference between the low-byte X and Y tile coordinates. */
static s16 get_byte_coordinate_chebyshev_distance(s32 start_x, s32 start_y, s32 end_x, s32 end_y) {
    end_x &= 0xFF;
    start_x &= 0xFF;
    end_x -= start_x;
    end_x = abs(end_x);
    end_y &= 0xFF;
    start_y &= 0xFF;
    end_y -= start_y;
    end_y = abs(end_y);
    if (end_x < end_y) {
        return end_y;
    }
    return end_x;
}

s16 get_tile_chebyshev_distance(SpriteFrameState *start_sprite, SpriteFrameState *end_sprite) {
    return get_byte_coordinate_chebyshev_distance(start_sprite->tile_x, start_sprite->tile_y, end_sprite->tile_x,
                                                  end_sprite->tile_y);
}
