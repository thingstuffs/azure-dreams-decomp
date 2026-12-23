#include "common.h"
#include "sdk/libgte.h"
#include "town/person.h"

/* Initialize a vector from the object's angle and assign its data pointer. */
void set_person_velocity_from_angle(TownObjectRecord *object, TownObjectRecord *unused_object, ObjectPosition *motion) {
    motion->velocity_x.v = (rcos(object->heading) << 8);
    motion->velocity_y.v = ((0 - rsin(object->heading)) << 8);
    motion->velocity_z.v = 0;
    object->state_callback = &apply_town_motion_step;
}
