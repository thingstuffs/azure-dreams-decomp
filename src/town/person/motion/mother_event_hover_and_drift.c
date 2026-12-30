/* actor output state. */
#include "town/person/motion/mother_event_hover_and_drift.h"
#include "town/person.h"
#include "town/person/position.h"

/* Floats the object 76 units above the surface found under it, bobbing up and down on a sine wave. */
void set_object_z_with_sine_offset(TownObjectRecord *object, ObjectPosition *position) {
    s32 value_offset;
    s16 base_value;

    base_value = query_ground_height(position);
    value_offset = advance_person_sine_offset(object);
    value_offset -= 0x4C;
    position->z.w.i = base_value + value_offset;
}

/* Keep bobbing over the ground. While the timer is positive, move eight units along positive Y and count down. */
void hover_person_and_drift_while_timed(TownObjectRecord *object, ObjectPosition *position) {
    set_object_z_with_sine_offset(object, position);
    if (object->timer > 0) {
        position->y.w.i += 8;
        object->timer--;
    }
}
