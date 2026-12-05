#include "common.h"
#include "town/player.h"
#include "town/person.h"
#include "town/person/motion.h"

#include "town/data.h"
#include "town/person/falling_effect_data.h"

/* Moves the object by its velocity and switches callbacks when vertical velocity is nonnegative. */
void move_object_velocity(TownObjectRecord *owner, ObjectPosition *position, SpriteFrameState *unused_output)
{
    s32 *velocity;
    s32 velocity_z;

    velocity = falling_object_xy_velocity;
    velocity_z = position->velocity_z.v;
    position->x.v += velocity[0];
    position->y.v += velocity[1];
    position->z.v += velocity_z;
    add_vertical_gravity(position);
    if (position->velocity_z.v >= 0) {
        owner->state_callback.as_pm = &step_falling_object;
    }
}
