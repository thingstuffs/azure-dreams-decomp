#include "common.h"
#include "shared/game_work.h"

#include "engine/graphics.h"
#include "engine/resource.h"
#include "slus/data.h"

/* Copy XYZ for all six outline points, then scale the first four about their center. */
void copy_and_scale_screen_outline_points(void)
{
    u16 *dst_x = scaled_window_quad_points;
    u16 *dst_base = dst_x;
    GameWork *state = &g_game_work;
    const SVECTOR *src_point = state->view.outline;
    s32 record_count = 0;
    const s16 *outline_z = &state->view.outline[0].vz;
    s32 z_index = 2;

    while (record_count < VIEW_OUTLINE_POINTS) {
        u16 coordinate = src_point->vx;
        src_point++;
        record_count++;
        *dst_x = coordinate;
        coordinate = outline_z[-1];
        dst_x += OUTLINE_POINT_HALFWORDS;
        dst_base[z_index - 1] = coordinate;
        coordinate = *outline_z;
        outline_z += sizeof(SVECTOR) / sizeof(s16);
        dst_base[z_index] = coordinate;
        z_index += OUTLINE_POINT_HALFWORDS;
    }

    scale_quad_points_about_center(scaled_window_quad_points, 6, 4);
}
