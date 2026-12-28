#include "common.h"
#include "town/player/record.h"
#include "town/person.h"
#include "town/person/state.h"
#include "town/event/motion.h"
#include "town/event/saved_motion_data.h"


/* Copy global state into the object and values, then conditionally call set_person_velocity_from_angle. */
void restore_person_heading_and_position(TownObjectRecord *object, TownObjectRecord *same_object, ObjectPosition *position) {
    u16 saved_value = town_saved_motion_heading;
    Fixed1616 *saved_values = town_saved_motion_pointer;

    object->heading = saved_value;
    if (saved_values != 0) {
        position->x.v = saved_values[0].v;
        position->y.v = saved_values[1].v;
        position->z.v = saved_values[2].v;
    }

    if (town_player_record.action_callback != update_player_with_orbit_effect_input) {
        set_person_velocity_from_angle(object, same_object, position);
    }
}
