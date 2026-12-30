#include "common.h"
#include "dungeon/system.h"
#include "sdk/libgte.h"
#include "shared/direction.h"

/* Checks successive angular gaps between four vectors, accepting zero vectors. */
s32 check_four_vector_half_turn_gaps(
    s16 x_a, s16 y_a, s16 x_b, s16 y_b,
    s16 x_c, s16 y_c, s16 x_d, s16 y_d) {
    s32 base_angle;
    s32 angle_c;
    s32 angle_b;
    s32 accepted;
    s32 gap_bc;
    s32 gap_cd;
    s32 y_a_shifted;
    s32 angle_d_or_gap_da;
    s32 angle_work;

    if (y_a == 0) {
        if (x_a == 0)
            return 1;
    }
    if (y_b == 0) {
        if (x_b == 0)
            return 1;
    }
    if (y_c == 0) {
        if (x_c == 0)
            return 1;
    }
    if (y_d == 0) {
        if (x_d == 0) {
            accepted = 1;
            return accepted;
        }
        y_a_shifted = y_a << 16;
    } else {
        y_a_shifted = y_a << 16;
    }

    base_angle = ratan2(y_a_shifted >> 16, x_a) & ANGLE_MASK;
    angle_b = ratan2(y_b, x_b) & ANGLE_MASK;
    angle_c = ratan2(y_c, x_c) & ANGLE_MASK;
    angle_d_or_gap_da = ratan2(y_d, x_d) & ANGLE_MASK;
    angle_d_or_gap_da = (angle_d_or_gap_da - base_angle) & ANGLE_MASK;
    angle_c = (angle_c - base_angle) & ANGLE_MASK;
    angle_b = (angle_b - base_angle) & ANGLE_MASK;
    angle_work = angle_c - angle_b;
    gap_bc = angle_work & ANGLE_MASK;
    angle_work = angle_d_or_gap_da - angle_c;
    gap_cd = angle_work & ANGLE_MASK;
    angle_work = ANGLE_FULL_TURN;
    angle_d_or_gap_da = angle_work - angle_d_or_gap_da;

    if (angle_b <= ANGLE_HALF_TURN && gap_bc <= ANGLE_HALF_TURN) {
        if (gap_cd > ANGLE_HALF_TURN) {
            accepted = 0;
            return accepted;
        }
        angle_d_or_gap_da = angle_d_or_gap_da <= ANGLE_HALF_TURN;
        if (angle_d_or_gap_da != 0) {
            accepted = 1;
            return accepted;
        }
    }
    accepted = 0;
    return accepted;
}
