/* Active object overlap.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8009263C.
 */
#include "town/scene/active_object_overlap_g00529.h"
#include "town/scene.h"

/*
 * Adds each box origin to its supplied offset and returns one only when all three inclusive
 * intervals overlap; touching faces count as overlap.
 */
s32 offset_boxes_overlap(CollisionBounds *box_a, ObjectPosition *offset_a, CollisionBounds *box_b, ObjectPosition *offset_b)
{
    s32 axis_a;
    s32 axis_b;

    if ((axis_a = offset_a->x.v + box_a->offset_x, axis_b = offset_b->x.v + box_b->offset_x, axis_b + box_b->size_x >= axis_a)
        && axis_a + box_a->size_x >= axis_b &&
        (axis_a = offset_a->y.v + box_a->offset_y, axis_b = offset_b->y.v + box_b->offset_y, axis_b + box_b->size_y >= axis_a)
            && axis_a + box_a->size_y >= axis_b &&
        (axis_a = offset_a->z.v + box_a->offset_z, axis_b = offset_b->z.v + box_b->offset_z, axis_b + box_b->size_z >= axis_a)
            && axis_a + box_a->size_z >= axis_b) {
        return 1;
    }
    return 0;
}

/* Checks whether the low 12-bit values differ by at most 511. */
s32 is_angle_within_tolerance(s32 value_a, s32 value_b) {
    return (u32) (((value_a & 0xFFF) - (value_b & 0xFFF)) + 0x1FF) < 0x3FFU;
}

/*
 * Searches the circular list for the first active node whose offset box overlaps the origin,
 * requiring a low-12-bit angle match within 511 for node types two and three.
 */
TownMotionListNode *find_overlapping_active_node(TownMotionListNode *origin) {
    CollisionBounds *node_field_c;
    ObjectPosition *node_field_8;
    ObjectPosition *origin_field_8;
    CollisionBounds *origin_field_c;
    TownMotionListNode *node;

    node = origin->next;
    origin_field_c = origin->bounds;
    origin_field_8 = origin->position;
    if (node != origin) {
        do {
            node_field_8 = node->position;
            node_field_c = node->bounds;
            if (node->active != 0) {
                if (((u32)(node->type - 2) >= 2U) ||
                    (is_angle_within_tolerance(node->angle, origin->angle) != 0)) {
                    if (offset_boxes_overlap(origin_field_c, origin_field_8, node_field_c, node_field_8) != 0) {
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
    return 0;
}
