#include "common.h"
#include "sdk/libc.h"
#include "town/player.h"

#include "town/map/surface_queries.h"
#include "town/data.h"

/* Puts the object at the given ground height and sets its vertical velocity to follow the slope, within a limit. */
void set_height_and_slope_velocity(ObjectPosition *motion, s32 ground_height, SVECTOR **slope_vector) {
    SVECTOR *plane;
    s32 x;
    s32 y;
    s32 ground_z;
    s32 abs_x;
    s32 abs_y;
    s32 clamp_value;

    player_slope_z_sync_flag = 1;
    ground_z = ground_height << 16;
    motion->z.v = ground_z;
    plane = *slope_vector;
    x = plane->vx;
    if ((x == 0 && plane->vy == 0) || plane->vz == 0) {
        motion->velocity_z.v = 0;
    } else {
        y = plane->vy;
        abs_x = x;
        abs_x = abs(abs_x);
        abs_y = y;
        abs_y = abs(abs_y);
        if (abs_y < abs_x) {
            motion->velocity_z.v = (((-motion->velocity_x.v) << 8) / plane->vz) * x / 256;
        } else {
            motion->velocity_z.v = (((-motion->velocity_y.v) << 8) / plane->vz) * y / 256;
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
