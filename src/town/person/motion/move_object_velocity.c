#include "common.h"
#include "town/player.h"
#include "town/person.h"
#include "town/person/motion.h"

#include "town/data.h"
#include "town/person/falling_effect_data.h"

/* Moves a rising object by the shared X and Y steps and its own Z speed; from the top of the arc, step_falling_object
 * takes over. */
void move_object_velocity(TownObjectRecord *owner, ObjectPosition *position, SpriteFrameState *unused_sprite)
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
        owner->state_callback = &step_falling_object;
    }
}
