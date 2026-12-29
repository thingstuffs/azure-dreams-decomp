#include "town/person/motion.h"
#include "common.h"
#include "shared/entity.h"
#include "town/person.h"



/* Use the remaining bounce count to select the Z launch velocity and install move_object_velocity. */
void set_bounce_velocity(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    position->velocity_z.v = bounce_launch_z_velocities[object->work_90];
    object->state_callback = &move_object_velocity;
}
