#include "common.h"
#include "sdk/libc.h"
#include "shared/entity.h"
#include "town/scene/collision.h"
#include "town/scene/motion.h"

/* Overlaps of the colliders in a ring: finds them and pushes the collider back on Y or Z.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Apply the Y response, increment its face count, and retain the other collider. */
void apply_collider_y_response(MovingCollider *collider, ObjectPosition *position, CollisionScratch *scratch) {
    int corrected_coord;
    if (scratch->suppress_y_response == 0) {
        corrected_coord = position->y.v - scratch->y_near;
        position->velocity_y.v = 0;
        position->y.v = corrected_coord;
    }
    collider->contact_counts[scratch->y_face_index]++;
    collider->slots[scratch->y_face_index] = scratch->other;
}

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

/*
 * Walks the collider ring, rejects disabled or separated boxes, and dispatches overlapping boxes to an axis response
 * using the signed face separations. Prefers the Z response when downward motion covers its penetration and the boxes
 * also overlap on X and Y; otherwise chooses the least penetration, then clears the per-face response flags.
 */
void resolve_collider_overlaps(MovingCollider *collider, ObjectPosition *position) {
    CollisionScratch *scratch;
    CollisionBounds *bounds;

    bounds = collider->head.bounds;
    scratch = (CollisionScratch *)0x1F800000;
    scratch->self_bounds = bounds;
    for (scratch->face_index = 0; scratch->face_index < CONTACT_FACE_COUNT; scratch->face_index++) {
        collider->contact_counts[scratch->face_index] = 0;
    }

    for (scratch->other = collider->head.next; scratch->other != &collider->head;
         scratch->other = scratch->other->next) {
        scratch->other_position = scratch->other->position;
        scratch->other_bounds = scratch->other->bounds;
        if (scratch->other->active == 0) {
            continue;
        }

        scratch->x_near =
            position->x.v + scratch->self_bounds->offset_x -
            (scratch->other_position->x.v + scratch->other_bounds->offset_x + scratch->other_bounds->size_x);
        if (scratch->x_near > 0) {
            continue;
        }
        scratch->x_far = position->x.v + scratch->self_bounds->offset_x + scratch->self_bounds->size_x -
                         (scratch->other_position->x.v + scratch->other_bounds->offset_x);
        if (scratch->x_far < 0) {
            continue;
        }
        scratch->y_near =
            position->y.v + scratch->self_bounds->offset_y -
            (scratch->other_position->y.v + scratch->other_bounds->offset_y + scratch->other_bounds->size_y);
        if (scratch->y_near > 0) {
            continue;
        }
        scratch->y_far = position->y.v + scratch->self_bounds->offset_y + scratch->self_bounds->size_y -
                         (scratch->other_position->y.v + scratch->other_bounds->offset_y);
        if (scratch->y_far < 0) {
            continue;
        }
        scratch->z_near =
            position->z.v + scratch->self_bounds->offset_z -
            (scratch->other_position->z.v + scratch->other_bounds->offset_z + scratch->other_bounds->size_z);
        if (scratch->z_near > 0) {
            continue;
        }
        scratch->z_far = position->z.v + scratch->self_bounds->offset_z + scratch->self_bounds->size_z -
                         (scratch->other_position->z.v + scratch->other_bounds->offset_z);
        if (scratch->z_far < 0) {
            continue;
        }
        if (abs(scratch->x_near) < abs(scratch->x_far)) {
            scratch->suppress_x_response = collider->response_flags[CONTACT_MAX_X];
            scratch->x_face_index = CONTACT_MIN_X;
        } else {
            scratch->x_near = scratch->x_far;
            scratch->suppress_x_response = collider->response_flags[CONTACT_MIN_X];
            scratch->x_face_index = CONTACT_MAX_X;
        }
        if (abs(scratch->y_near) < abs(scratch->y_far)) {
            scratch->suppress_y_response = collider->response_flags[CONTACT_MAX_Y];
            scratch->y_face_index = CONTACT_MIN_Y;
        } else {
            scratch->y_near = scratch->y_far;
            scratch->suppress_y_response = collider->response_flags[CONTACT_MIN_Y];
            scratch->y_face_index = CONTACT_MAX_Y;
        }
        if (abs(scratch->z_near) < abs(scratch->z_far)) {
            scratch->suppress_z_response = collider->response_flags[CONTACT_MAX_Z];
            scratch->z_face_index = CONTACT_MIN_Z;
        } else {
            scratch->z_near = scratch->z_far;
            scratch->suppress_z_response = collider->response_flags[CONTACT_MIN_Z];
            scratch->z_face_index = CONTACT_MAX_Z;
        }
        if (scratch->x_near == 0) {
            if (scratch->y_near == 0) {
                continue;
            }
            if (scratch->z_near == 0) {
                continue;
            }
        }
        if (scratch->y_near == 0 && scratch->z_near == 0) {
            continue;
        }
        if (scratch->z_near > 0 && position->velocity_z.v >= scratch->z_near && scratch->x_near != 0 &&
            scratch->y_near != 0) {
            apply_collider_z_response(collider, position, scratch);
            continue;
        }

        if (abs(scratch->x_near) < abs(scratch->y_near)) {
            if (abs(scratch->y_near) >= abs(scratch->z_near) && abs(scratch->x_near) >= abs(scratch->z_near)) {
                apply_collider_z_response(collider, position, scratch);
            } else {
                apply_collision_entry_adjustment(collider, position, scratch);
            }
        } else if (abs(scratch->y_near) >= abs(scratch->z_near)) {
            apply_collider_z_response(collider, position, scratch);
        } else {
            apply_collider_y_response(collider, position, scratch);
        }
    }

    for (scratch->face_index = 0; scratch->face_index < CONTACT_FACE_COUNT; scratch->face_index++) {
        collider->response_flags[scratch->face_index] = 0;
    }
}
