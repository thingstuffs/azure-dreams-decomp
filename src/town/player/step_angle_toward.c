#include "common.h"
#include "town/player.h"
#include "shared/direction.h"

/* Steps toward the target angle along the shorter 12-bit arc. */
s32 step_angle_toward(s32 angle_or_delta, s32 target_angle, s32 step) {
    s32 unwrapped_start_angle;
    s32 start_angle;

    angle_or_delta &= ANGLE_MASK;
    target_angle &= ANGLE_MASK;
    if (angle_or_delta == target_angle) {
        return target_angle;
    }

    start_angle = angle_or_delta;
    unwrapped_start_angle = start_angle + ANGLE_FULL_TURN;
    angle_or_delta = unwrapped_start_angle - target_angle;
    angle_or_delta &= ANGLE_MASK;
    if (angle_or_delta < ANGLE_HALF_TURN) {
        angle_or_delta -= step;
        if (angle_or_delta >= 0) {
            return start_angle - step;
        }
    } else {
        angle_or_delta += step;
        if (angle_or_delta <= ANGLE_FULL_TURN) {
            return start_angle + step;
        }
    }
    return target_angle;
}
