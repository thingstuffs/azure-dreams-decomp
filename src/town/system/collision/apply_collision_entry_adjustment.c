#include "common.h"
#include "shared/game_work.h"
#include "town/scene/collision.h"

/*
 * Push the collider out in X and stop it there when suppress_x_response is 0; also count the contact and note the
 * other collider on that side.
 */
void apply_collision_entry_adjustment(MovingCollider *state_base, ObjectPosition *motion, CollisionScratch *scratch)
{
    int adjusted_value;
    if (scratch->suppress_x_response == 0) {
        adjusted_value = motion->x.v - scratch->x_near;
        motion->velocity_x.v = 0;
        motion->x.v = adjusted_value;
    }
    state_base->contact_counts[scratch->x_face_index]++;
    state_base->slots[scratch->x_face_index] = scratch->other;
}
