#include "common.h"
#include "shared/entity.h"
#include "town/player.h"


/* Add 0x20000 to the position's vertical increment. */
void add_vertical_gravity(ObjectPosition *position) {
    position->velocity_z.v += WORLD_UNITS(2);
}
