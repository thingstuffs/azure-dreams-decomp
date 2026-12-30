/* Active object overlap. */
#include "town/system/collision/collider_overlap_tests.h"
#include "town/scene.h"
#include "shared/direction.h"

/*
 * Adds each box origin to its supplied offset and returns one only when all three inclusive
 * intervals overlap; touching faces count as overlap.
 */
s32 offset_boxes_overlap(CollisionBounds *box_a, ObjectPosition *position_a, CollisionBounds *box_b,
                         ObjectPosition *position_b) {
    s32 axis_a;
    s32 axis_b;

    if ((axis_a = position_a->x.v + box_a->offset_x, axis_b = position_b->x.v + box_b->offset_x,
         axis_b + box_b->size_x >= axis_a) &&
        axis_a + box_a->size_x >= axis_b &&
        (axis_a = position_a->y.v + box_a->offset_y, axis_b = position_b->y.v + box_b->offset_y,
         axis_b + box_b->size_y >= axis_a) &&
        axis_a + box_a->size_y >= axis_b &&
        (axis_a = position_a->z.v + box_a->offset_z, axis_b = position_b->z.v + box_b->offset_z,
         axis_b + box_b->size_z >= axis_a) &&
        axis_a + box_a->size_z >= axis_b) {
        return 1;
    }
    return 0;
}

/* Checks whether the low 12-bit values differ by at most 511. */
s32 is_angle_within_tolerance(s32 value_a, s32 value_b) {
    return (u32)(((value_a & ANGLE_MASK) - (value_b & ANGLE_MASK)) + 0x1FF) < 0x3FFU;
}

/*
 * Searches the circular list for the first active node whose offset box overlaps the origin,
 * requiring a low-12-bit angle match within 511 for node types two and three.
 */
SceneCollider *find_overlapping_active_node(SceneCollider *origin) {
    CollisionBounds *node_bounds;
    ObjectPosition *node_position;
    ObjectPosition *origin_position;
    CollisionBounds *origin_bounds;
    SceneCollider *node;

    node = origin->next;
    origin_bounds = origin->bounds;
    origin_position = origin->position;
    if (node != origin) {
        do {
            node_position = node->position;
            node_bounds = node->bounds;
            if (node->active != 0) {
                if (node->mode < COLLIDER_FACE_AND_STAND || node->mode > COLLIDER_FACE_NO_CARRY ||
                    (is_angle_within_tolerance(node->angle, origin->angle) != 0)) {
                    if (offset_boxes_overlap(origin_bounds, origin_position, node_bounds, node_position) != 0) {
                        return node;
                    }
                }
            }
            node = node->next;
            if (node == origin) {
                break;
            }
        } while (1);
    }
    return NULL;
}
