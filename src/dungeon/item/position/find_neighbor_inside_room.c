#include "common.h"
#include "shared/dir_step.h"
#include "dungeon/item/position.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/direction.h"

/* Store the heading to the first neighbor in an active room and return 1, or return 0 if none qualifies. */
s32 find_neighbor_inside_room(SpriteFrameState *sprite, s16 *direction_out) {
    s32 direction;

    for (direction = 0; direction < DIRECTION_COUNT; direction++) {
        if ((s16)find_active_room_at_tile((sprite->tile_x + (u16)dir_step_x[direction]) & 0xFFFF,
                                          (sprite->tile_y + (u16)dir_step_y[direction]) & 0xFFFF) >= 0) {
            *direction_out = direction << DIRECTION_SHIFT;
            return 1;
        }
    }
    return 0;
}
