#include "common.h"
#include "shared/entity.h"
#include "sdk/libgte.h"
#include "town/player/object.h"
#include "town/player/position.h"

/* Interpolate the position toward an angle-based offset until the countdown expires. */
void interpolate_position_by_angle_offset(TownPlayerRecord *motion, ObjectPosition *position) {
    u16 ticks_left;
    s32 old_y;

    ticks_left = motion->timer - 1;
    motion->timer = ticks_left;
    if ((ticks_left << 0x10) > 0) {
        position->x.v =
            ((rsin(motion->facing) << 9)
             + (motion->move_target_x << 0x10)
             + position->x.v) / 2;
        position->y.v =
            ((rcos(motion->facing) << 9)
             + (motion->move_target_y << 0x10)
             + (old_y = position->y.v)) / 2;
        return;
    }
    clear_object_velocity(position);
    motion->timer = 7;
    motion->sub_callback = move_position_toward_target_and_finish;
}
