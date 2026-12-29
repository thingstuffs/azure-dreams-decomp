#include "common.h"
#include "shared/entity.h"
#include "town/scene/flags.h"
/* Convert the height to 16.16, set Z to it, stop vertical motion and set collider response flag 1. */
void stop_at_max_z(MovingCollider *collider, ObjectPosition *position, s32 height) {
    collider->response_flags[CONTACT_MAX_Z] = 1;
    position->z.v = height << 0x10;
    position->velocity_z.v = 0;
}
