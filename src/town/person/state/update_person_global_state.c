#include "common.h"
#include "town/player/record.h"
#include "town/person.h"
#include "town/person/state.h"
#include "town/event/motion.h"
#include "town/event/saved_motion_data.h"


/* Copy global state into the object and values, then conditionally call set_person_velocity_from_angle. */
void update_person_global_state(TownObjectRecord *object, TownObjectRecord *same_object, ObjectPosition *position) {
    u16 saved_value = town_saved_motion_heading;
    Fixed1616 *saved_values = town_saved_motion_pointer;

    object->heading = saved_value;
    if (saved_values != 0) {
        position->x.v = saved_values[0].v;
        position->y.v = saved_values[1].v;
        position->z.v = saved_values[2].v;
    }

    if (scene_object_payload_alias.action_callback != update_input_motion_and_action) {
        set_person_velocity_from_angle(object, same_object, position);
    }
}
