/* actor output state. */
#include "town/person/actor_output_state_g00671.h"
#include "town/person.h"
#include "town/person/position.h"

/* Set the object value to its base plus the source value minus 76. */
void set_object_z_from_lookup(TownObjectRecord *object, ObjectPosition *position) {
    s32 value_offset;
    s16 base_value;

    base_value = query_lowered_transform_position(position);
    value_offset = advance_person_sine_offset(object);
    value_offset -= 0x4C;
    position->z.w.i = base_value + value_offset;
}

/* Update the output, adding eight while the state's countdown is positive. */
void raise_object_while_counter_runs(TownObjectRecord *object, ObjectPosition *position) {
    set_object_z_from_lookup(object, position);
    if (object->timer > 0) {
        position->y.w.i += 8;
        object->timer--;
    }
}
