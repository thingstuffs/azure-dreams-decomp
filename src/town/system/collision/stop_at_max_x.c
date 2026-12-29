#include "common.h"
#include "town/scene/flags.h"

/* Set X to its upper bound, stop X motion and set collider response flag 3. */
void stop_at_max_x(MovingCollider *collider, ObjectPosition *position, s32 y) {
    collider->response_flags[CONTACT_MAX_X] = 1;
    position->x.v = y;
    position->velocity_x.v = 0;
}
