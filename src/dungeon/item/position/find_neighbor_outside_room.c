#include "common.h"
#include "shared/dir_step.h"
#include "dungeon/item/position.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "shared/sprite_frame_state.h"

/* Finds the first neighboring direction with a negative probe result. */
s32 find_neighbor_outside_room(SpriteFrameState *sprite, s16 *direction) {
    s32 neighbor;

    for (neighbor = 0; neighbor < DIRECTION_COUNT; neighbor++) {
        if ((s16)find_active_room_at_tile((sprite->tile_x + (u16)dir_step_x[neighbor]) & 0xFFFF,
                                          (sprite->tile_y + (u16)dir_step_y[neighbor]) & 0xFFFF) < 0) {
            *direction = neighbor << DIRECTION_SHIFT;
            return 1;
        }
    }
    return 0;
}
