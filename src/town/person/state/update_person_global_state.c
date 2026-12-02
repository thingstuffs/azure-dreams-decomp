#include "common.h"
#include "town/player/record.h"
#include "town/person.h"
#include "town/person/state.h"
#include "town/event/motion.h"
#include "town/event/saved_motion_data.h"


/* Copy global state into the object and values, then conditionally call set_person_velocity_from_angle. */
void update_person_global_state(void *object, s32 call_arg, ObjectPosition *values) {
    u16 saved_value = D_80100D62;
    IntVector3 *saved_values = town_saved_motion_pointer;

    *(u16 *)((u8 *)object + 0x72) = saved_value;
    if (saved_values != 0) {
        values->x.v = saved_values->x;
        values->y.v = saved_values->y;
        values->z.v = saved_values->z;
    }

    if (scene_object_payload_alias.action_callback != update_input_motion_and_action) {
        set_person_velocity_from_angle(object, call_arg, values);
    }
}
