#include "common.h"

#include "engine/resource.h"
#include "sdk/libc.h"

enum { QUAD_VERTEX_COUNT = 4 };

/* Scale four XYZ points about their center, capping coordinates at 0x7FFF. */
void scale_quad_points_about_center(s16 *points, s32 scale_num, s32 scale_den)
{
    s32 center[4];
    s32 point_idx;
    s32 coord;

    memset(center, 0, sizeof(center));

    for (point_idx = 0; point_idx < QUAD_VERTEX_COUNT; point_idx++) {
        center[0] += points[point_idx * OUTLINE_POINT_HALFWORDS];
        center[1] += points[point_idx * OUTLINE_POINT_HALFWORDS + 1];
        center[2] += points[point_idx * OUTLINE_POINT_HALFWORDS + 2];
    }

    center[0] /= QUAD_VERTEX_COUNT;
    center[1] /= QUAD_VERTEX_COUNT;
    center[2] /= QUAD_VERTEX_COUNT;

    for (point_idx = 0; point_idx < QUAD_VERTEX_COUNT; point_idx++) {
        coord = ((points[point_idx * OUTLINE_POINT_HALFWORDS] - center[0]) * scale_num) / scale_den + center[0];
        if (coord > 0x7FFF) {
            coord = 0x7FFF;
        }
        points[point_idx * OUTLINE_POINT_HALFWORDS] = coord;

        coord = ((points[point_idx * OUTLINE_POINT_HALFWORDS + 1] - center[1]) * scale_num) / scale_den + center[1];
        if (coord > 0x7FFF) {
            coord = 0x7FFF;
        }
        points[point_idx * OUTLINE_POINT_HALFWORDS + 1] = coord;

        coord = ((points[point_idx * OUTLINE_POINT_HALFWORDS + 2] - center[2]) * scale_num) / scale_den + center[2];
        if (coord > 0x7FFF) {
            coord = 0x7FFF;
        }
        points[point_idx * OUTLINE_POINT_HALFWORDS + 2] = coord;
    }
}
