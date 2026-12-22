#include "town/scene/collision.h"

/* Apply the Z response, increment its face count, and retain the other collider. */
void apply_collider_z_response(MovingCollider *collider, ObjectPosition *position, CollisionScratch *scratch)
{
    int adjusted_value;
    if (scratch->face_z == 0) {
        adjusted_value = position->z.v - scratch->z_near;
        position->velocity_z.v = 0;
        position->z.v = adjusted_value;
    }
    collider->pending_flags[scratch->axis_z]++;
    collider->slots[scratch->axis_z] = scratch->other;
}
