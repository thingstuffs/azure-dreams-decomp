#include "town/scene/collision.h"

/* Apply the Y response, increment its face count, and retain the other collider. */
void apply_collider_y_response(MovingCollider *collider, ObjectPosition *position, CollisionScratch *scratch)
{
    int corrected_coord;
    if (scratch->suppress_y_response == 0) {
        corrected_coord = position->y.v - scratch->y_near;
        position->velocity_y.v = 0;
        position->y.v = corrected_coord;
    }
    collider->contact_counts[scratch->y_face_index]++;
    collider->slots[scratch->y_face_index] = scratch->other;
}
