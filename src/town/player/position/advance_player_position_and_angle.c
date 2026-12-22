#include "town/player/initialize_record_with_handler_table_api.h"
#include "town/player/record.h"
#include "common.h"
#include "town/person/position.h"
#include "town/player/position.h"
#include "shared/sprite_frame_state.h"



/* Advance the position toward its target and update its angle. */
void advance_player_position_and_angle(TownPlayerRecord *work_data, ObjectPosition *position_data, SpriteFrameState *sprite) {
    u16 steps_left;
    s32 remaining;

    steps_left = --work_data->timer;
    remaining = (s16)steps_left;
    if (remaining <= 0) {
        position_data->x.v = work_data->target_x << 16;
        position_data->y.v = work_data->target_y << 16;
        initialize_record_with_handler_table(work_data, position_data, sprite);
    } else {
        s32 x;
        s32 y;

        x = position_data->x.v;
        position_data->x.v = x +
            ((work_data->target_x << 16) - x) / remaining;
        y = position_data->y.v;
        position_data->y.v = y +
            ((work_data->target_y << 16) - y) / work_data->timer;
    }
    position_data->z.w.i = query_lowered_transform_position(position_data);
}
