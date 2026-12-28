#include "common.h"
#include "town/scene/flags.h"

/* Puts the position's Y at the given bound, stops its Y speed and sets response flag 4 of the collider. */
void stop_at_min_y(MovingCollider *collider, ObjectPosition *position, s32 value) {
    collider->response_flags[4] = 1;
    position->y.v = value;
    position->velocity_y.v = 0;
}
