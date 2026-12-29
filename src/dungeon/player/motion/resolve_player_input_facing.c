#include "common.h"
#include "shared/game_work.h"
#include "dungeon/player/motion.h"
#include "shared/entity.h"
#include "shared/pad_state.h"

/* The pad octant precedes subtraction of direction_offset and conversion to heading units. */
enum InputOctant {
    INPUT_OCTANT_RIGHT = 0, /* Use the direction for right before compensating for the view */
    INPUT_OCTANT_DOWN_RIGHT = 1, /* Use the direction for down and right before compensating for the view */
    INPUT_OCTANT_DOWN = 2, /* Use the direction for down before compensating for the view */
    INPUT_OCTANT_DOWN_LEFT = 3, /* Use the direction for down and left before compensating for the view */
    INPUT_OCTANT_LEFT = 4, /* Use the direction for left before compensating for the view */
    INPUT_OCTANT_UP_LEFT = 5, /* Use the direction for up and left before compensating for the view */
    INPUT_OCTANT_UP = 6, /* Use the direction for up before compensating for the view */
    INPUT_OCTANT_UP_RIGHT = 7, /* Use the direction for up and right before compensating for the view */
};

/* The signed result in resolve_player_input_facing holds a heading or an unset marker before masking. */
enum InputFacingResult {
    INPUT_FACING_UNSET = -1, /* Skip stepped turning until the pad supplies a direction */
};

/* Converts directional input to an angle, optionally stepping from the current angle, and updates flags. */
u16 resolve_player_input_facing(s16 direction_offset, s16 *flags, s16 *angle) {
    u32 input = (u16)g_game_work.controller.held;
    s32 directions;
    s16 result = INPUT_FACING_UNSET;

    directions = input & PAD_DIRECTIONS;
    if (!(input & PAD_TRIANGLE)) {
        *flags &= ~PAD_DIRECTIONS;
    }
    switch (input >> 12) {
    case PAD_RIGHT >> 12:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (INPUT_OCTANT_RIGHT - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_RIGHT | PAD_DOWN) >> 12: {
        s32 offset = direction_offset;

        result = (INPUT_OCTANT_DOWN_RIGHT - offset) << DIRECTION_SHIFT;
        *flags = (*flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    case PAD_DOWN >> 12:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (INPUT_OCTANT_DOWN - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_DOWN | PAD_LEFT) >> 12: {
        s32 offset = direction_offset;

        result = (INPUT_OCTANT_DOWN_LEFT - offset) << DIRECTION_SHIFT;
        *flags = (*flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    case PAD_LEFT >> 12:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (INPUT_OCTANT_LEFT - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_LEFT | PAD_UP) >> 12: {
        s32 offset = direction_offset;

        result = (INPUT_OCTANT_UP_LEFT - offset) << DIRECTION_SHIFT;
        *flags = (*flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    case PAD_UP >> 12:
        if (!((u16)*flags & directions)) {
            s32 offset = direction_offset;

            result = (INPUT_OCTANT_UP - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_UP | PAD_RIGHT) >> 12: {
        s32 offset = direction_offset;

        result = (INPUT_OCTANT_UP_RIGHT - offset) << DIRECTION_SHIFT;
        *flags = (*flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    default:
        *flags &= ~PAD_DIRECTIONS;
        break;
    }
    *flags &= ~PLAYER_TURNING;
    if (angle != NULL && result != INPUT_FACING_UNSET) {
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
