#include "town/person/motion.h"
#include "common.h"
#include "shared/entity.h"
#include "town/person.h"



/* Load the indexed state value and install the object callback. */
void set_bounce_velocity(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    position->velocity_z.v = bounce_launch_z_velocities[object->work_90];
    object->state_callback = &move_object_velocity;
}
