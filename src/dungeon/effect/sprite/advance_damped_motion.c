#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "sdk/libc.h"


#include "dungeon/effect/sprite_effect_count_data.h"
#include "shared/entity.h"
#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"
#include "dungeon/effect/sprite.h"

/* Advance and damp motion, flagging completion when the timer expires or motion slows. */
void advance_damped_motion(RingSparkBody *spark, ObjectPosition *motion) {
    s32 x_velocity;
    s32 y_velocity;
    s32 speed;
    s32 y_speed;
    u16 timer;
    u16 counter;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    x_velocity = motion->velocity_x.v;
    y_velocity = *&motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v = x_velocity - ((x_velocity >> 3) + (x_velocity >> 4));
    motion->velocity_y.v = y_velocity - ((y_velocity >> 3) + (y_velocity >> 4));

    timer = spark->ticks_left - 1;
    counter = sprite_effect_update_count + 1;
    spark->ticks_left = timer;
    sprite_effect_update_count = counter;

    if ((s16)timer > 0) {
        speed = motion->velocity_x.w.i;
        y_speed = motion->velocity_y.w.i;
        speed += y_speed;
        speed = abs(speed);
        if (speed >= 4) {
            return;
        }
    }

    NODE_HEADER(spark)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}
