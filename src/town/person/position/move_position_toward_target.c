#include "common.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "town/person/position.h"

/* Moves the object to its target over its timer, on the surface but never below height 0; on arrival also calls
 * reset_person_animation_and_script_handler. */
void move_position_toward_target(TownObjectRecord *object, ObjectPosition *position_data, SpriteFrameState *sprite) {
    s16 remaining_count;
    s32 remaining;

    remaining_count = --object->timer;
    remaining = remaining_count;
    if (remaining <= 0) {
        position_data->x.v = object->target_x << 16;
        position_data->y.v = object->target_y << 16;
        reset_person_animation_and_script_handler(object, position_data, sprite);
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
