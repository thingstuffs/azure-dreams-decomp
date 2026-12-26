#include "common.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/collection.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Moves the sprite into place, bobs it, and marks it for removal after it moves out. */
void old_wheel_update_hovering_sprite(BettingScoreSprite *state_data, ObjectPosition *motion_data) {
    if (state_data->game->state == WHEEL_BET) {
        state_data->state = WHEEL_SIGN_GO;
    }
    switch (state_data->state) {
    case WHEEL_SIGN_COME:
    {
        s32 position;

        position = motion_data->z.v;
        position += 0x100000;
        motion_data->z.v = position;
        if (position >= (s32)0xFF900000) {
            state_data->phase = 0;
            motion_data->velocity_z.v = WORLD_UNITS(-4);
            state_data->state = WHEEL_SIGN_SWING;
            return;
        }
        return;
    }

    case WHEEL_SIGN_SWING:
    {
        s32 old_speed;
        s32 position;
        s32 speed;

        position = motion_data->z.v;
        old_speed = motion_data->velocity_z.v;
        position += old_speed;
        motion_data->z.v = position;
        speed = motion_data->velocity_z.v;
        speed += 0x4000;
        motion_data->velocity_z.v = speed;
        if (speed == 0x40000) {
            state_data->state = WHEEL_SIGN_SWING_BACK;
            return;
        }
        return;
    }

    case WHEEL_SIGN_SWING_BACK:
    {
        s32 position;
        s32 speed;

        position = motion_data->z.v;
        speed = motion_data->velocity_z.v;
        position += speed;
        motion_data->z.v = position;
        motion_data->velocity_z.v -= WORLD_UNITS(1) / 2;
        if (motion_data->velocity_z.v == WORLD_UNITS(-4)) {
            state_data->state = WHEEL_SIGN_SWING;
            return;
        }
        return;
    }

    case WHEEL_SIGN_SINE:
    {
        u16 phase;

        phase = (state_data->phase + 1) & 0x7F;
        state_data->phase = phase;
        motion_data->z.v = (rsin_8006A3A4(phase << 6) << 7) + 0xFF900000;
        return;
    }

    case WHEEL_SIGN_GO:
    {

        motion_data->z.v -= WORLD_UNITS(16);
        if (motion_data->z.v <= (s32)0xFE000000) {
            u16 *flags = &NODE_HEADER(state_data)->flags;

            *flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
        return;
    }
    }
}
