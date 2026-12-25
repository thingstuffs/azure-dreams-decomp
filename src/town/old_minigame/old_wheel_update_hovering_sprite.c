#include "common.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/collection.h"
#include "shared/object_node_flags.h"

/* Moves the sprite into place, bobs it, and marks it for removal after it moves out. */
void old_wheel_update_hovering_sprite(BettingScoreSprite *state_data, ObjectPosition *motion_data) {
    if (state_data->game->state == 2) {
        state_data->state = 3;
    }
    switch (state_data->state) {
    case 0:
    {
        s32 position;

        position = motion_data->z.v;
        position += 0x100000;
        motion_data->z.v = position;
        if (position >= (s32)0xFF900000) {
            state_data->phase = 0;
            motion_data->velocity_z.v = -0x40000;
            state_data->state = 1;
            return;
        }
        return;
    }

    case 1:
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
            state_data->state = 2;
            return;
        }
        return;
    }

    case 2:
    {
        s32 position;
        s32 speed;

        position = motion_data->z.v;
        speed = motion_data->velocity_z.v;
        position += speed;
        motion_data->z.v = position;
        motion_data->velocity_z.v -= 0x8000;
        if (motion_data->velocity_z.v == -0x40000) {
            state_data->state = 1;
            return;
        }
        return;
    }

    case 0xF0:
    {
        u16 phase;

        phase = (state_data->phase + 1) & 0x7F;
        state_data->phase = phase;
        motion_data->z.v = (rsin_8006A3A4(phase << 6) << 7) + 0xFF900000;
        return;
    }

    case 3:
    {

        motion_data->z.v -= 0x100000;
        if (motion_data->z.v <= (s32)0xFE000000) {
            u16 *flags = &NODE_HEADER(state_data)->flags;

            *flags |= NODE_REMOVE;
            scene_object_flags |= 0x8000;
        }
        return;
    }
    }
}
