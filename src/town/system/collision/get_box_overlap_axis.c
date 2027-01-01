#include "common.h"
#include "town/scene/collision.h"
#include "town/scene/motion.h"
#include "town/scene/motion/overlap_data.h"

/* Choose the axis of least absolute overlap. Subtract the signed amount from the first box's coordinate
 * to bring the faces together. Return NULL if any axis has a gap or at least two have zero overlap. */
CollisionOverlap *get_box_overlap_axis(SceneCollider *first_box, MovingCollider *second_box) {
    s32 *a_bounds = &first_box->bounds->offset_x;
    s32 *b_bounds = &second_box->head.bounds->offset_x;
    s32 *a_position = &first_box->position->x.v;
    s32 *b_position = &second_box->head.position->x.v;
    s32 a_min_x, b_min_x, a_min_y, b_min_y, a_min_z, b_min_z;
    s32 overlap_x, overlap_x_alt, overlap_y, overlap_y_alt, overlap_z, overlap_z_alt, a_max_x;
    s32 abs_x, abs_x_alt, abs_y, abs_y_alt, abs_z, abs_z_alt;
    s32 depth_x, depth_y, depth_z_for_x, depth_z_for_y, y_shallower_z, x_shallower_z, y_shallower_z_alt;

    a_min_x = a_position[0] + a_bounds[0];
    b_min_x = b_position[0] + b_bounds[0];
    overlap_x = a_min_x - (b_min_x + b_bounds[3]);
    if (overlap_x > 0)
        return NULL;
    a_max_x = a_min_x + a_bounds[3];
    overlap_x_alt = a_max_x - b_min_x;
    x_shallower_z = 0;
    if (overlap_x_alt < 0)
        return NULL;

    a_min_y = a_position[1] + a_bounds[1];
    b_min_y = b_position[1] + b_bounds[1];
    overlap_y = a_min_y - (b_min_y + b_bounds[4]);
    if (overlap_y > 0)
        return NULL;
    overlap_y_alt = (a_min_y + a_bounds[4]) - b_min_y;
    x_shallower_z = 0;
    if (overlap_y_alt < 0)
        return NULL;

    a_min_z = a_position[2] + a_bounds[2];
    b_min_z = b_position[2] + b_bounds[2];
    overlap_z = a_min_z - (b_min_z + b_bounds[5]);
    if (overlap_z > 0)
        return NULL;
    overlap_z_alt = (a_min_z + a_bounds[5]) - b_min_z;
    if (overlap_z_alt < 0)
        return NULL;

    /* BYTES: without the loop that runs once, two of the values end up in swapped registers and do not match. */
    do {
        abs_x = __builtin_abs(overlap_x);
    } while (0);
    abs_x_alt = __builtin_abs(overlap_x_alt);
    if (abs_x_alt < abs_x)
        overlap_x = overlap_x_alt;
    abs_y = __builtin_abs(overlap_y);
    abs_y_alt = __builtin_abs(overlap_y_alt);
    if (abs_y_alt < abs_y)
        overlap_y = overlap_y_alt;
    abs_z = __builtin_abs(overlap_z);
    abs_z_alt = __builtin_abs(overlap_z_alt);
    if (abs_z_alt < abs_z)
        overlap_z = overlap_z_alt;

    if (overlap_x == 0) {
        if (overlap_y == 0)
            return NULL;
        if (overlap_z == 0)
            return NULL;
    }
    if (overlap_y == 0) {
        if (overlap_z == 0)
            return NULL;
    }

    depth_x = __builtin_abs(overlap_x);
    depth_y = __builtin_abs(overlap_y);
    if (depth_x < depth_y) {
        depth_z_for_x = __builtin_abs(overlap_z);
        y_shallower_z = depth_y < depth_z_for_x;
        if (y_shallower_z || (x_shallower_z = depth_x < depth_z_for_x) != 0) {
            box_overlap[0].axis = TOWN_OVERLAP_X;
            box_overlap[0].penetration = overlap_x;
            return box_overlap;
        }
    } else {
        depth_z_for_y = __builtin_abs(overlap_z);
        y_shallower_z_alt = depth_y < depth_z_for_y;
        if (y_shallower_z_alt) {
            box_overlap[0].axis = TOWN_OVERLAP_Y;
            box_overlap[0].penetration = overlap_y;
            return box_overlap;
        }
    }
    box_overlap[0].axis = TOWN_OVERLAP_Z;
    box_overlap[0].penetration = overlap_z;
    return box_overlap;
}
