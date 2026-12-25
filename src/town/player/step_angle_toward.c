#include "common.h"
#include "town/player.h"
#include "shared/direction.h"

/* Steps toward the target angle along the shorter 12-bit arc. */
s32 step_angle_toward(s32 angle_delta, s32 target_angle, s32 step) {
    s32 wrapped_angle;
    s32 start_angle;

    angle_delta &= ANGLE_MASK;
    target_angle &= ANGLE_MASK;
    if (angle_delta == target_angle) {
        return target_angle;
    }

    start_angle = angle_delta;
    wrapped_angle = start_angle + ANGLE_FULL_TURN;
    angle_delta = wrapped_angle - target_angle;
    angle_delta &= ANGLE_MASK;
    if (angle_delta < ANGLE_HALF_TURN) {
        angle_delta -= step;
        if (angle_delta >= 0) {
            return start_angle - step;
        }
    } else {
        angle_delta += step;
        if (angle_delta <= ANGLE_FULL_TURN) {
            return start_angle + step;
        }
    }
    return target_angle;
}
