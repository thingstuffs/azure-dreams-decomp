#include "common.h"
#include "sdk/libc.h"
#include "town/player.h"

#include "town/map/surface_queries.h"
#include "town/data.h"

/* Computes and clamps a vector-based adjustment, then updates the town object. */
void set_height_and_slope_velocity(ObjectPosition *obj, s32 base_value, TownMapVector **vec_ptr)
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
    obj->z.v = initial_base_value;
    vec = *vec_ptr;
    x = vec->x;
    if ((x == 0 && vec->y == 0) || (base_value = vec->z) == 0) {
        obj->velocity_z.v = 0;
    } else {
        y = vec->y;
        abs_x = x;
        abs_x = abs(abs_x);
        abs_y = y;
        abs_y = abs(abs_y);
        if (abs_y < abs_x) {
            adjustment = (((-obj->velocity_x.v) << 8) / base_value) * x;
        } else {
            adjustment = (((-obj->velocity_y.v) << 8) / base_value) * y;
        }
        if (adjustment < 0) {
            adjustment = (adjustment + 0xFF) >> 8;
            obj->velocity_z.v = adjustment;
        } else {
            adjustment >>= 8;
            obj->velocity_z.v = adjustment;
        }
        clamp_value = obj->velocity_z.v;
        if (clamp_value > 0xCC000) {
            obj->velocity_z.v = 0xCC000;
        } else if (clamp_value < -0xCC000) {
            obj->velocity_z.v = -0xCC000;
        }
    }
    copy_z_to_collision_motion(obj);
}
