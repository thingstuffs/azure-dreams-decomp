#include "common.h"
#include "shared/game_work.h"
#include "dungeon/player/motion.h"
#include "shared/entity.h"
#include "shared/pad_state.h"

/* Converts directional input to an angle, optionally stepping from the current angle, and updates flags. */
u16 resolve_player_input_facing(s16 direction_offset, s16 *flags, s16 *angle) {
    u32 input = (u16)g_game_work.controller.held;
    s32 directions;
    s16 result = -1;

    directions = input & PAD_DIRECTIONS;
    if (!(input & PAD_TRIANGLE)) {
        *flags &= ~PAD_DIRECTIONS;
    }
    switch (input >> 12) {
    case PAD_RIGHT >> 12:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (0 - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_RIGHT | PAD_DOWN) >> 12: {
        s32 offset = direction_offset;

        result = (1 - offset) << DIRECTION_SHIFT;
        *flags = (*flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    case PAD_DOWN >> 12:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (2 - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_DOWN | PAD_LEFT) >> 12: {
        s32 offset = direction_offset;

        result = (3 - offset) << DIRECTION_SHIFT;
        *flags = (*flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    case PAD_LEFT >> 12:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (4 - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_LEFT | PAD_UP) >> 12: {
        s32 offset = direction_offset;

        result = (5 - offset) << DIRECTION_SHIFT;
        *flags = (*flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    case PAD_UP >> 12:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (6 - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_UP | PAD_RIGHT) >> 12: {
        s32 offset = direction_offset;

        result = (7 - offset) << DIRECTION_SHIFT;
        *flags = (*flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    default:
        *flags &= ~PAD_DIRECTIONS;
        break;
    }
    *flags &= ~PLAYER_TURNING;
    if (angle != NULL && result != -1) {
        *angle = *angle & ANGLE_HALF_TURN ? *angle | FACING_SIGN_BITS : *angle & (ANGLE_HALF_TURN - 1);
        result = result & ANGLE_HALF_TURN ? result | FACING_SIGN_BITS : result & (ANGLE_HALF_TURN - 1);
        if (__builtin_abs(*angle - result) > ANGLE_HALF_TURN) {
            result = (*angle & ~ANGLE_MASK) | (result & ANGLE_MASK);
        }
        if (*angle < result) {
            result = *angle + ANGLE_STEP;
            *flags |= PLAYER_TURNING;
        } else if (result < *angle) {
            result = *angle - ANGLE_STEP;
            *flags |= PLAYER_TURNING;
        }
    }
    return result & ANGLE_MASK;
}
