#include "common.h"
#include "shared/sprite_frame_state.h"
#include "dungeon.h"



/* Returns the Chebyshev distance between two record positions. */
s32 get_tile_chebyshev_distance(SpriteFrameState *start_record, SpriteFrameState *end_record) {
    return get_byte_coordinate_chebyshev_distance(start_record->tile_x, start_record->tile_y, end_record->tile_x, end_record->tile_y);
}
