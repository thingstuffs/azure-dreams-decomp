#include "common.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "town/person/position.h"

/* Moves the position toward the object's target over the remaining steps, then lowers its height by 0x40
 * and clamps it with get_clamped_transform_coordinate. */
void move_position_toward_target(TownObjectRecord *object, ObjectPosition *position_data, SpriteFrameState *sprite) {
    u16 remaining_count;
    s32 remaining;

    remaining_count = --object->timer;
    remaining = (s16)remaining_count;
    if (remaining <= 0) {
        position_data->x.v = object->target_x << 16;
        position_data->y.v = object->target_y << 16;
        apply_object_setup_and_update(object, position_data, sprite);
    } else {
        s32 current_x;
        s32 current_y;

        current_x = position_data->x.v;
        position_data->x.v = current_x +
            ((object->target_x << 16) - current_x) / remaining;

        current_y = position_data->y.v;
        position_data->y.v = current_y +
            ((object->target_y << 16) - current_y) / object->timer;
    }

    position_data->z.w.i = position_data->z.w.i - 0x40;
    position_data->z.w.i = get_clamped_transform_coordinate(position_data);
}
