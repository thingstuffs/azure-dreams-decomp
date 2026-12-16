#include "common.h"
#include "town/scene/collision.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "town/scene/motion.h"

/*
 * Walks the collider ring, rejects disabled or separated boxes, and dispatches overlapping boxes
 * to an axis response using the signed face separations. Prefers the Z response when vertical
 * motion covers its separation; otherwise chooses the least penetration, then clears the per-face
 * response flags.
 */
void resolve_collider_overlaps(MovingCollider *collider, ObjectPosition *position) {
    CollisionScratch *scratch;
    CollisionBounds *bounds;
    CollisionBounds *other_bounds;
    s32 shift_x;
    s32 shift_y;
    s32 shift_z;
    s32 min_separation;
    s32 face_index;
    s32 self_size;
    CollisionBounds *box_operand;
    s32 size_x;
    register s32 axis_operand;

    bounds = collider->head.bounds;
    scratch = (CollisionScratch *)0x1F800000;
    scratch->face_index = 0;
    scratch->self_bounds = bounds;
    do {
        collider->pending_flags[scratch->face_index] = 0;
        face_index = scratch->face_index + 1;
        scratch->face_index = face_index;
    } while (face_index < 6);

    scratch->other = collider->head.next;
    for (; scratch->other != &collider->head; scratch->other = scratch->other->next) {
        SceneCollider *other;
        SceneCollider *object_ref;
        CollisionBounds *self_box;
        ObjectPosition *other_pos;
        s32 self_offset;
        s32 other_edge;
        s32 other_offset;
        void *other_pos_6;
        s32 separation;
        s32 other_edge_6;
        CollisionBounds *self_box_3;
        ObjectPosition *other_pos_5;
        CollisionBounds *other_box;
        s32 self_offset_3;
        s32 other_edge_5;
        void *other_pos_4;
        s32 separation_3;
        s32 other_edge_4;
        CollisionBounds *self_box_2;
        ObjectPosition *other_pos_3;
        CollisionBounds *other_box_2;
        s32 self_offset_2;
        s32 other_edge_3;
        void *other_pos_2;
        s32 separation_2;
        s32 other_edge_2;
        s32 max_shift;
        s32 max_depth;
        s32 abs_x;
        s32 y_depth;
        s32 z_depth;
        s32 abs_z;

        scratch->other_position = scratch->other->position;
        other = scratch->other;
        other_bounds = other->bounds;
        scratch->other_bounds = other_bounds;
        object_ref = scratch->other;
        if (object_ref->active == 0) {
            continue;
        }

        self_box = scratch->self_bounds;
        do {
            min_separation = position->x.v;
        } while (0);
        self_offset = self_box->offset_x;
        other_pos = scratch->other_position;
        min_separation += self_offset;
        other_edge = other_pos->x.v;
        other_offset = other_bounds->offset_x;
        size_x = other_bounds->size_x;
        other_edge += other_offset;
        other_edge += size_x;
        min_separation -= other_edge;
        scratch->x_near = min_separation;
        if (min_separation > 0) {
            continue;
        }

        box_operand = scratch->self_bounds;
        separation = position->x.v;
        other_pos_6 = (void *)box_operand->offset_x;
        self_size = box_operand->size_x;
        box_operand = scratch->other_bounds;
        separation += (s32)other_pos_6;
        other_pos_6 = scratch->other_position;
        box_operand = (void *)box_operand->offset_x;
        other_edge_6 = ((ObjectPosition *)other_pos_6)->x.v;
        separation += self_size;
        other_edge_6 += (s32)box_operand;
        separation -= other_edge_6;
        scratch->x_far = separation;
        if (separation < 0) {
            continue;
        }

        self_box_3 = scratch->self_bounds;
        do {
            min_separation = position->y.v;
            self_offset_3 = self_box_3->offset_y;
        } while (0);
        other_box = scratch->other_bounds;
        min_separation += self_offset_3;
        other_pos_5 = scratch->other_position;
        box_operand = (void *)other_box->offset_y;
        other_edge_5 = other_pos_5->y.v;
        axis_operand = other_box->size_y;
        other_edge_5 += (s32)box_operand;
        other_edge_5 += axis_operand;
        min_separation -= other_edge_5;
        scratch->y_near = min_separation;
        if (min_separation > 0) {
            continue;
        }

        box_operand = scratch->self_bounds;
        separation_3 = position->y.v;
        other_pos_4 = (void *)box_operand->offset_y;
        self_size = box_operand->size_y;
        box_operand = scratch->other_bounds;
        separation_3 += (s32)other_pos_4;
        other_pos_4 = scratch->other_position;
        box_operand = (void *)box_operand->offset_y;
        other_edge_4 = ((ObjectPosition *)other_pos_4)->y.v;
        separation_3 += self_size;
        other_edge_4 += (s32)box_operand;
        separation_3 -= other_edge_4;
        scratch->y_far = separation_3;
        if (separation_3 < 0) {
            continue;
        }

        self_box_2 = scratch->self_bounds;
        do {
            min_separation = position->z.v;
            self_offset_2 = self_box_2->offset_z;
        } while (0);
        other_box_2 = scratch->other_bounds;
        min_separation += self_offset_2;
        other_pos_3 = scratch->other_position;
        box_operand = (void *)other_box_2->offset_z;
        other_edge_3 = other_pos_3->z.v;
        axis_operand = other_box_2->size_z;
        other_edge_3 += (s32)box_operand;
        other_edge_3 += axis_operand;
        min_separation -= other_edge_3;
        scratch->z_near = min_separation;
        if (min_separation > 0) {
            continue;
        }

        box_operand = scratch->self_bounds;
        separation_2 = position->z.v;
        other_pos_2 = (void *)box_operand->offset_z;
        self_size = box_operand->size_z;
        box_operand = scratch->other_bounds;
        separation_2 += (s32)other_pos_2;
        other_pos_2 = scratch->other_position;
        box_operand = (void *)box_operand->offset_z;
        other_edge_2 = ((ObjectPosition *)other_pos_2)->z.v;
        separation_2 += self_size;
        other_edge_2 += (s32)box_operand;
        separation_2 -= other_edge_2;
        scratch->z_far = separation_2;
        if (separation_2 < 0) {
            continue;
        }

        axis_operand = scratch->x_near;
        max_shift = scratch->x_far;
        axis_operand = abs(axis_operand);
        max_depth = max_shift;
        max_depth = abs(max_depth);
        axis_operand = axis_operand < max_depth;
        if (axis_operand) {
            scratch->face_x = collider->response_flags[3];
            scratch->axis_x = 2;
        } else {
            scratch->x_near = max_shift;
            scratch->face_x = collider->response_flags[2];
            scratch->axis_x = 3;
        }

        axis_operand = scratch->y_near;
        max_shift = scratch->y_far;
        axis_operand = abs(axis_operand);
        max_depth = max_shift;
        max_depth = abs(max_depth);
        axis_operand = axis_operand < max_depth;
        if (axis_operand) {
            scratch->face_y = collider->response_flags[5];
            scratch->axis_y = 4;
        } else {
            scratch->y_near = max_shift;
            scratch->face_y = collider->response_flags[4];
            scratch->axis_y = 5;
        }

        axis_operand = scratch->z_near;
        max_shift = scratch->z_far;
        axis_operand = abs(axis_operand);
        max_depth = max_shift;
        max_depth = abs(max_depth);
        axis_operand = axis_operand < max_depth;
        if (axis_operand) {
            scratch->face_z = collider->response_flags[1];
            scratch->axis_z = 0;
        } else {
            scratch->z_near = max_shift;
            scratch->face_z = collider->response_flags[0];
            scratch->axis_z = 1;
        }

        shift_x = scratch->x_near;
        if (shift_x == 0) {
            if (scratch->y_near == 0) {
                continue;
            }
            if (scratch->z_near == 0) {
                continue;
            }
        }
        shift_y = scratch->y_near;
        if (shift_y == 0 && scratch->z_near == 0) {
            continue;
        }
        shift_z = scratch->z_near;
        if (shift_z > 0 && position->velocity_z.v >= shift_z && shift_x != 0 && shift_y != 0) {
            apply_collider_z_response(collider, position, scratch);
            continue;
        }

        abs_x = abs(scratch->x_near);
        y_depth = abs(scratch->y_near);
        if (abs_x < y_depth) {
            z_depth = scratch->z_near;
            abs_z = z_depth;
            abs_z = abs(abs_z);
            z_depth = y_depth < abs_z;
            if (!z_depth) {
                z_depth = abs_x < abs_z;
                if (!z_depth) {
                    apply_collider_z_response(collider, position, scratch);
                    continue;
                }
            }
            apply_collision_entry_adjustment(collider, position, scratch);
            continue;
        }
        z_depth = scratch->z_near;
        z_depth = abs(z_depth);
        if (y_depth >= z_depth) {
            apply_collider_z_response(collider, position, scratch);
            continue;
        }
        apply_collider_y_response(collider, position, scratch);
    }

    scratch->face_index = 0;
    do {
        collider->response_flags[scratch->face_index] = 0;
        face_index = scratch->face_index + 1;
        scratch->face_index = face_index;
    } while (face_index < 6);
}
