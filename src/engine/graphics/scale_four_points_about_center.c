#include "common.h"
#include "shared/game_work.h"

#include "engine/graphics.h"
#include "engine/resource.h"
#include "slus/data.h"

/* Copy XYZ for all six outline points, then scale the first four about their center. */
void copy_and_scale_screen_outline_points(void)
{
    u16 *dst_first = scaled_window_quad_points;
    u16 *dst_base = dst_first;
    GameWork *state = &g_game_work;
    const SVECTOR *src_first = state->view.outline;
    s32 record_count = 0;
    const s16 *src_third = &state->view.outline[0].vz;
    s32 z_index = 2;

    do {
        u16 field_value = src_first->vx;
        src_first++;
        record_count++;
        *dst_first = field_value;
        field_value = src_third[-1];
        dst_first += 4;
        dst_base[z_index - 1] = field_value;
        field_value = *src_third;
        src_third += sizeof(SVECTOR) / sizeof(s16);
        dst_base[z_index] = field_value;
        z_index += 4;
    } while (record_count < 6);

    scale_quad_points_about_center(scaled_window_quad_points, 6, 4);
}
