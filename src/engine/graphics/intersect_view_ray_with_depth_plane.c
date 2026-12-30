#include "common.h"
#include "engine/effect.h"

/*
 * Intersects the view ray with target_z and clamps X/Y to +/-0x7FF0. Returns one for a Z delta
 * below 0x40 or a result farther than 0x1000 from the start on either axis.
 */
s16 intersect_view_ray_with_depth_plane(SVECTOR *start, SVECTOR *end, SVECTOR *intersection, s16 target_z) {
    s32 delta_z;
    s32 x;
    s32 y;
    s16 clamped_x;
    s16 clamped_y;

    delta_z = end->vz - start->vz;
    if (delta_z < 0x40) {
        return 1;
    }

    x = ((end->vx - start->vx) * (target_z - end->vz)) / delta_z + end->vx;
    y = ((end->vy - start->vy) * (target_z - end->vz)) / delta_z + end->vy;

    if (x >= -0x7FF0) {
        clamped_x = 0x7FF0;
        if (x < 0x7FF1) {
            clamped_x = x;
        }
    } else {
        clamped_x = -0x7FF0;
    }
    intersection->vx = clamped_x;

    if (y >= -0x7FF0) {
        clamped_y = 0x7FF0;
        if (y < 0x7FF1) {
            clamped_y = y;
        }
    } else {
        clamped_y = -0x7FF0;
    }
    intersection->vy = clamped_y;
    intersection->vz = target_z;

    if (intersection->vx < start->vx - 0x1000) {
        return 1;
    }
    if (start->vx + 0x1000 < intersection->vx) {
        return 1;
    }
    if (intersection->vy < start->vy - 0x1000) {
        return 1;
    }
    return start->vy + 0x1000 < intersection->vy;
}
