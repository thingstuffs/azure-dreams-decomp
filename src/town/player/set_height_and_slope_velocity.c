#include "common.h"
#include "sdk/libc.h"
#include "town/player.h"

#include "town/map/surface_queries.h"
#include "town/data.h"

/* Computes and clamps a vector-based adjustment, then updates the town object. */
void set_height_and_slope_velocity(ObjectPosition *motion, s32 base_value, TownMapVector **vec_ptr)
{
    TownMapVector *vec;
    s32 x;
    s32 y;
    s32 initial_base_value;
    s32 abs_x;
    s32 abs_y;
    s32 adjustment;
    s32 clamp_value;

    player_slope_z_sync_flag = 1;
    initial_base_value = base_value << 16;
    motion->z.v = initial_base_value;
    vec = *vec_ptr;
    x = vec->x;
    if ((x == 0 && vec->y == 0) || vec->z == 0) {
        motion->velocity_z.v = 0;
    } else {
        y = vec->y;
        abs_x = x;
        abs_x = abs(abs_x);
        abs_y = y;
        abs_y = abs(abs_y);
        if (abs_y < abs_x) {
            adjustment = (((-motion->velocity_x.v) << 8) / vec->z) * x;
        } else {
            adjustment = (((-motion->velocity_y.v) << 8) / vec->z) * y;
        }
        if (adjustment < 0) {
            adjustment = (adjustment + 0xFF) >> 8;
            motion->velocity_z.v = adjustment;
        } else {
            adjustment >>= 8;
            motion->velocity_z.v = adjustment;
        }
        clamp_value = motion->velocity_z.v;
        if (clamp_value > 0xCC000) {
            motion->velocity_z.v = WORLD_UNITS(51) / 4;
        } else if (clamp_value < -0xCC000) {
            motion->velocity_z.v = WORLD_UNITS(-51) / 4;
        }
    }
    copy_z_to_collision_motion(motion);
}
