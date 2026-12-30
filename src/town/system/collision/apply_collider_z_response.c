#include "town/scene/collision.h"

/* Apply the Z response, increment its face count, and retain the other collider. */
void apply_collider_z_response(MovingCollider *collider, ObjectPosition *position, CollisionScratch *scratch) {
    int corrected_coord;
    if (scratch->suppress_z_response == 0) {
        corrected_coord = position->z.v - scratch->z_near;
        position->velocity_z.v = 0;
        position->z.v = corrected_coord;
    }
    collider->contact_counts[scratch->z_face_index]++;
    collider->slots[scratch->z_face_index] = scratch->other;
}
