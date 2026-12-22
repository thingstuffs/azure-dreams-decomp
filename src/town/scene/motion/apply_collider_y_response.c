#include "town/scene/collision.h"

/* Apply the Y response, increment its face count, and retain the other collider. */
void apply_collider_y_response(MovingCollider *collider, ObjectPosition *position, CollisionScratch *scratch)
{
    int adjusted_value;
    if (scratch->face_y == 0) {
        adjusted_value = position->y.v - scratch->y_near;
        position->velocity_y.v = 0;
        position->y.v = adjusted_value;
    }
    collider->pending_flags[scratch->axis_y]++;
    collider->slots[scratch->axis_y] = scratch->other;
}
