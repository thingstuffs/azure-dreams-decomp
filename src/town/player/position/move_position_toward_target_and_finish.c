#include "town/player/initialize_record_with_handler_table_api.h"
#include "common.h"
#include "town/player/object.h"
#include "town/player/position.h"


/* Move the position toward its target until the countdown expires, then finish the move. */
void move_position_toward_target_and_finish(TownPlayerRecord *motion, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 steps_left;
    s16 y_steps_left;

    steps_left = (motion->timer -= 1);
    if (steps_left > 0) {
        position->x.v += (((s32) motion->move_target_x << 16) - position->x.v) / steps_left;
        position->y.v += (((s32) motion->move_target_y << 16)
            - position->y.v) / (y_steps_left = motion->timer);
        return;
    }
    position->x.w.i = motion->move_target_x;
    position->y.w.i = motion->move_target_y;
    clear_object_velocity(position);
    initialize_record_with_handler_table(motion, (position), sprite);
}
