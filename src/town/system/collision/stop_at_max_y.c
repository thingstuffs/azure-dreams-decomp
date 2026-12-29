#include "common.h"
#include "town/scene/flags.h"

/* Set Y to its upper bound, stop Y motion and set collider response flag 5. */
void stop_at_max_y(MovingCollider *collider, ObjectPosition *position, s32 y) {
    collider->response_flags[CONTACT_MAX_Y] = 1;
    position->y.v = y;
    position->velocity_y.v = 0;
}
