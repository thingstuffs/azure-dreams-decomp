#include "common.h"
#include "sdk/libgte.h"
#include "town/person.h"

/* Set the person's level velocity from its heading and let apply_town_motion_step move it from then on. */
void set_person_velocity_from_angle(TownObjectRecord *object, TownObjectRecord *unused_object, ObjectPosition *motion) {
    motion->velocity_x.v = (rcos(object->heading) << 8);
    motion->velocity_y.v = ((0 - rsin(object->heading)) << 8);
    motion->velocity_z.v = 0;
    object->state_callback = &apply_town_motion_step;
}
