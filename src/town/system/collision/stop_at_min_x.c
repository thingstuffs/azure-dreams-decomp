#include "common.h"
#include "town/scene/flags.h"

/* Sets the record flag and initializes the state with the supplied value. */
void stop_at_min_x(MovingCollider *collider, ObjectPosition *position, s32 y) {
    collider->response_flags[CONTACT_MIN_X] = 1;
    position->x.v = y;
    position->velocity_x.v = 0;
}
