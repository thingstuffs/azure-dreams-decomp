#include "town/player/position.h"

// Store the new three-component value and its difference from the previous value.
void store_position_and_compute_delta(ObjectPosition *position)
{
    town_collision_motion.velocity_x.v = position->x.v - town_collision_motion.x.v;
    town_collision_motion.velocity_y.v = position->y.v - town_collision_motion.y.v;
    town_collision_motion.velocity_z.v = position->z.v - town_collision_motion.z.v;
    town_collision_motion.x.v = position->x.v;
    town_collision_motion.y.v = position->y.v;
    town_collision_motion.z.v = position->z.v;
}
