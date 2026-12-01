#include "common.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"


#include "dungeon/effect/sprite_effect_count_data.h"
#include "shared/entity.h"

/* Advance and damp motion, flagging completion when the timer expires or motion slows. */
void advance_damped_motion(void *actor, ObjectPosition *motion) {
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

    timer = *(u16 *)((u8 *)actor + 0x30) - 1;
    counter = sprite_effect_update_count + 1;
    ((u16 *)actor)[24] = timer;
    sprite_effect_update_count = counter;

    if ((s16)timer > 0) {
        speed = *(s16 *)((u8 *)motion + 0xE);
        y_speed = *(s16 *)((u8 *)motion + 0x12);
        speed += y_speed;
        speed = abs(speed);
        if (speed >= 4) {
            return;
        }
    }

    *(u16 *)((u8 *)actor - 2) |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}
