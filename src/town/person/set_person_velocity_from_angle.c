#include "common.h"
#include "m2c_compat.h"
#include "sdk/libgte.h"
#include "town/person.h"

/* Initialize a vector from the object's angle and assign its data pointer. */
void set_person_velocity_from_angle(TownObjectRecord *object, void *unusedContext, ObjectPosition *outputVector) {
    outputVector->velocity_x.v = (rcos(object->heading) << 8);
    outputVector->velocity_y.v = ((0 - rsin(object->heading)) << 8);
    outputVector->velocity_z.v = 0;
    object->state_callback.as_pm = &apply_town_motion_step;
}
