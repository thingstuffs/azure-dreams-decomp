#include "common.h"
#include "shared/entity.h"
#include "town/player/position.h"


/* Adds each of the three motion increments to its corresponding position component. */
void add_motion_deltas_to_position(ObjectPosition *motion) {
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
}
