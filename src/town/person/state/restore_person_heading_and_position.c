#include "common.h"
#include "town/player/record.h"
#include "town/person.h"
#include "town/person/state.h"
#include "town/event/motion.h"
#include "town/event/saved_motion_data.h"

/* Gives the person the saved heading and, if there is one, the saved position; when the player is not in
 * update_player_with_orbit_effect_input, the person moves along the heading. */
void restore_person_heading_and_position(TownObjectRecord *object, TownObjectRecord *same_object,
                                         ObjectPosition *position) {
    u16 saved_heading = town_saved_motion_heading;
    Fixed1616 *saved_position = town_saved_motion_pointer;

    object->heading = saved_heading;
    if (saved_position != NULL) {
        position->x.v = saved_position[0].v;
        position->y.v = saved_position[1].v;
        position->z.v = saved_position[2].v;
    }

    if (town_player_record.action_callback != update_player_with_orbit_effect_input) {
        set_person_velocity_from_angle(object, same_object, position);
    }
}
