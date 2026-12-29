#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "sdk/libc.h"


#include "dungeon/effect/sprite_effect_count_data.h"
#include "shared/entity.h"
#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"
#include "dungeon/effect/sprite.h"

/* Moves a ring spark with damped speed and removes it when its time is up or the sum of its X and Y speeds is under 4
 * either way. */
void advance_damped_motion(RingSparkBody *spark, ObjectPosition *motion) {
    s32 x_velocity;
    s32 y_velocity;
    s32 velocity_sum;
    s32 y_speed;
    s16 timer;
    u16 counter;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    x_velocity = motion->velocity_x.v;
    y_velocity = motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v = x_velocity - ((x_velocity >> 3) + (x_velocity >> 4));
    motion->velocity_y.v = y_velocity - ((y_velocity >> 3) + (y_velocity >> 4));

    counter = sprite_effect_update_count + 1;
    timer = --spark->ticks_left;
    sprite_effect_update_count = counter;

    if (timer > 0) {
        velocity_sum = motion->velocity_x.w.i;
        y_speed = motion->velocity_y.w.i;
        velocity_sum += y_speed;
        velocity_sum = abs(velocity_sum);
        if (velocity_sum >= 4) {
            return;
        }
    }

    NODE_MARK_REMOVE(spark);
}
