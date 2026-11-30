#include "common.h"
#include "town/event/motion_step_data.h"
#include "town/player/position.h"


/* Applies the global offsets scaled by 64 to the object and updates it. */
#include "town/person.h"

void apply_town_motion_step(void *unused_first, void *unused_second, ObjectPosition *object) {
    object->velocity_x.v += town_motion_x_step << 6;
    object->velocity_y.v += town_motion_y_step << 6;
    add_motion_deltas_to_position(object);
}
