#include "common.h"
#include "shared/game_work.h"
#include "town/scene/collision.h"

/*
 * Push the collider out in X and stop it there when suppress_x_response is 0; also count the contact and note the
 * other collider on that side.
 */
void apply_collision_entry_adjustment(MovingCollider *collider, ObjectPosition *motion, CollisionScratch *scratch)
{
    int corrected_coord;
    if (scratch->suppress_x_response == 0) {
        corrected_coord = motion->x.v - scratch->x_near;
        motion->velocity_x.v = 0;
        motion->x.v = corrected_coord;
    }
    collider->contact_counts[scratch->x_face_index]++;
    collider->slots[scratch->x_face_index] = scratch->other;
}
