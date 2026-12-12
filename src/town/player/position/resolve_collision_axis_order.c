#include "common.h"
#include "shared/entity.h"
#include "town/scene/motion/offset_queries.h"
#include "m2c_compat.h"
#include "sdk/libc.h"
#include "town/player.h"
#include "town/player/position.h"

s16 call_callee_8008_c_570_global_800_d_0414_parameter(IntVector3 *input_value, s32 parameter);
s16 call_callee_8008_c_610_global_800_d_0418_parameter(IntVector3 *input_value, s32 parameter);
s16 call_callee_8008_c_6_b_8_global_800_d_041_c_parameter(IntVector3 *input_value, s32 parameter);

/*
 * Chooses whether to apply X then Y boundary correction or Y then X from the signs of
 * town_collision_motion and probes at the previous axis positions. For diagonal movement, uses the
 * combined previous-position probe or the offsets within the 64-unit tile to choose the order.
 */
void resolve_collision_axis_order(ObjectPosition *position) {
    s32 probe_coord;
    TownPositionQueryScratch probe;
    ObjectPosition *motion;
    ObjectPosition *probe_ptr;
    ObjectPosition *pos_x_neg_y_motion;
    ObjectPosition *neg_x_pos_y_motion;
    ObjectPosition *neg_xy_motion;
    s32 neg_x_pos_y_x;
    s32 neg_xy_x;
    s32 y_step_or_side;
    s32 pos_x_hit;
    s32 pos_x_neg_y_y;
    s32 neg_y_hit;
    s32 neg_x_boundary;
    s32 neg_xy_boundary;
    s32 pos_xy_test;
    s32 pos_x_neg_y_test;
    s32 axis_test;

    motion = &town_collision_motion;
    if (motion->velocity_x.v > 0) {
        if (motion->velocity_y.v > 0) {
            s32 boundary_test;
            s32 x_hit;
            probe.position.x = position->x.v - motion->velocity_x.v;
            probe.position.y = position->y.v;
            probe.position.z = position->z.v;
            x_hit = position->x.v < (evaluate_primary_probe_samples(&probe.position, 0) << 0x10);
            x_hit ^= 1;
            probe.position.x = position->x.v;
            probe.position.y = position->y.v - motion->velocity_y.v;
            probe.position.z = position->z.v;
            boundary_test = call_callee_8008_c_610_global_800_d_0418_parameter(&probe.position, 0) << 0x10;
            boundary_test = position->y.v < boundary_test;
            boundary_test ^= 1;
            if (x_hit == 0) {
                probe_ptr = /* BYTES: the page pointer is built once and shared across the branches. */ (ObjectPosition *)0x80100000;
                if (boundary_test == 0) {
                    s32 x_offset;
                    s32 y_offset;
                    x_offset = ((u16)position->x.w.i);
                    y_offset = ((u16)position->y.w.i);
                    x_offset &= 0x3F;
                    y_offset &= 0x3F;
                    x_offset = x_offset < y_offset;
                    if (x_offset == 0) {
                        correct_boundaries_then_clamp_x(position);
                        return;
                    }
                    clamp_x_then_correct_boundaries(position);
                    return;
                }
            } else {
                probe_ptr = /* BYTES: the page pointer is built once and shared across the branches. */ (ObjectPosition *)0x80100000;
            }
            probe_ptr -= 0x1A40 / sizeof(ObjectPosition);
            probe.position.x = position->x.v - probe_ptr->velocity_x.v;
            pos_x_neg_y_y = position->y.v;
            pos_xy_test = probe_ptr->velocity_y.v;

            y_step_or_side = 0;
            probe.position.y = pos_x_neg_y_y - pos_xy_test;
            probe.position.z = position->z.v - pos_xy_test;
            pos_xy_test = position->x.v < (evaluate_primary_probe_samples(&probe.position, y_step_or_side) << 0x10);
            pos_xy_test ^= 1;
            if (pos_xy_test != 0) {
                clamp_x_then_correct_boundaries(position);
                return;
            }
            correct_boundaries_then_clamp_x(position);
            return;
        }
        if (motion->velocity_y.v < 0) {
            probe.position.x = position->x.v - motion->velocity_x.v;
            probe.position.y = position->y.v;
            probe.position.z = position->z.v;
            pos_x_hit = position->x.v < (evaluate_primary_probe_samples(&probe.position, 1) << 0x10);
            pos_x_hit ^= 1;
            probe.position.x = position->x.v;
            probe.position.y = position->y.v - motion->velocity_y.v;
            probe.position.z = position->z.v;
            neg_y_hit = (call_callee_8008_c_6_b_8_global_800_d_041_c_parameter(&probe.position, 0) << 0x10) >= position->y.v;
            if (pos_x_hit == 0) {
                pos_x_neg_y_motion = /* BYTES: the page pointer is built once and shared across the branches. */ (ObjectPosition *)0x80100000;
                if (neg_y_hit == 0) {
                    s32 x_offset;
                    s32 absolute_y;
                    x_offset = ((u16)position->x.w.i);
                    absolute_y = position->y.w.i;
                    x_offset &= 0x3F;
                    absolute_y = abs(absolute_y);
                    absolute_y &= 0x3F;
                    x_offset = x_offset < absolute_y;
                    if (x_offset != 0) {
                        clamp_x_then_correct_boundaries(position);
                        return;
                    }
                    correct_boundaries_then_clamp_x(position);
                    return;
                }
            } else {
                pos_x_neg_y_motion = /* BYTES: the page pointer is built once and shared across the branches. */ (ObjectPosition *)0x80100000;
            }
            pos_x_neg_y_motion -= 0x1A40 / sizeof(ObjectPosition);
            probe.position.x = position->x.v - pos_x_neg_y_motion->velocity_x.v;
            pos_x_neg_y_y = position->y.v;
            pos_x_neg_y_test = pos_x_neg_y_motion->velocity_y.v;

            y_step_or_side = 1;
            probe.position.y = pos_x_neg_y_y - pos_x_neg_y_test;
            probe.position.z = position->z.v - pos_x_neg_y_test;
            pos_x_neg_y_test = position->x.v >= (evaluate_primary_probe_samples(&probe.position, y_step_or_side) << 0x10);
            if (pos_x_neg_y_test != 0) {
                clamp_x_then_correct_boundaries(position);
                return;
            } else {
                correct_boundaries_then_clamp_x(position);
                return;
            }
        }
    }
    {
        ObjectPosition *neg_x_motion;
        neg_x_motion = &town_collision_motion;
        if (neg_x_motion->velocity_x.v < 0) {
            if (neg_x_motion->velocity_y.v > 0) {
                s32 y_test;
                s32 hit_a;
                probe.position.x = position->x.v - neg_x_motion->velocity_x.v;
                probe.position.y = position->y.v;
                probe.position.z = position->z.v;
                neg_x_boundary = call_callee_8008_c_570_global_800_d_0414_parameter(&probe.position, 0);
                neg_x_pos_y_x = position->x.v;
                probe.position.x = neg_x_pos_y_x;
                hit_a = (neg_x_boundary << 0x10) >= neg_x_pos_y_x;
                probe.position.y = position->y.v - neg_x_motion->velocity_y.v;
                probe.position.z = position->z.v;
                y_test = call_callee_8008_c_610_global_800_d_0418_parameter(&probe.position, 1);
                probe_coord = position->y.v;
                y_test <<= 0x10;
                probe_coord = probe_coord < y_test;
                y_test = probe_coord ^ 1;
                if (hit_a == 0) {
                    neg_x_pos_y_motion = /* BYTES: the page pointer is built once and shared across the branches. */ (ObjectPosition *)0x80100000;
                    if (y_test == 0) {
                        s32 y_offset;
                        s32 absolute_x = abs(position->x.w.i);
                        y_offset = ((u16)position->y.w.i);
                        absolute_x &= 0x3F;
                        y_offset &= 0x3F;
                        if (absolute_x < y_offset) {
                            clamp_x_then_correct_boundaries(position);
                            return;
                        }
                        correct_boundaries_then_clamp_x(position);
                        return;
                    }
                } else {
                    neg_x_pos_y_motion = /* BYTES: the page pointer is built once and shared across the branches. */ (ObjectPosition *)0x80100000;
                }
                neg_x_pos_y_motion -= 0x1A40 / sizeof(ObjectPosition);
                probe.position.x = position->x.v - neg_x_pos_y_motion->velocity_x.v;
                pos_x_neg_y_y = position->y.v;
                probe_coord = neg_x_pos_y_motion->velocity_y.v;

                y_step_or_side = 0;
                probe.position.y = pos_x_neg_y_y - probe_coord;
                probe.position.z = position->z.v - probe_coord;
                axis_test = (call_callee_8008_c_570_global_800_d_0414_parameter(&probe.position, y_step_or_side) << 0x10) < position->x.v;
                axis_test ^= 1;
                if (axis_test != 0) {
                    clamp_x_then_correct_boundaries(position);
                    return;
                }
                correct_boundaries_then_clamp_x(position);
                return;
            }
            if (neg_x_motion->velocity_y.v < 0) {
                s32 hit_b;
                probe.position.x = position->x.v - neg_x_motion->velocity_x.v;
                probe.position.y = position->y.v;
                probe.position.z = position->z.v;
                neg_xy_boundary = call_callee_8008_c_570_global_800_d_0414_parameter(&probe.position, 1);
                neg_xy_x = position->x.v;
                probe.position.x = neg_xy_x;
                hit_b = (neg_xy_boundary << 0x10) >= neg_xy_x;
                probe.position.y = position->y.v - neg_x_motion->velocity_y.v;
                probe.position.z = position->z.v;
                axis_test = call_callee_8008_c_6_b_8_global_800_d_041_c_parameter(&probe.position, 1);
                probe_coord = position->y.v;
                axis_test <<= 0x10;
                axis_test = axis_test < probe_coord;
                axis_test ^= 1;
                if (hit_b == 0) {
                    neg_xy_motion = /* BYTES: the page pointer is built once and shared across the branches. */ (ObjectPosition *)0x80100000;
                    if (axis_test == 0) {
                        s32 y_offset;
                        s32 absolute_x = abs(position->x.w.i);
                        y_offset = (s16)position->y.w.i;
                        absolute_x &= 0x3F;
                        y_offset = abs(y_offset);
                        y_offset &= 0x3F;
                        if (absolute_x < y_offset) {
                            correct_boundaries_then_clamp_x(position);
                            return;
                        }
                        clamp_x_then_correct_boundaries(position);
                        return;
                    }
                } else {
                    neg_xy_motion = /* BYTES: the page pointer is built once and shared across the branches. */ (ObjectPosition *)0x80100000;
                }
                neg_xy_motion -= 0x1A40 / sizeof(ObjectPosition);
                probe.position.x = position->x.v - neg_xy_motion->velocity_x.v;
                pos_x_neg_y_y = position->y.v;
                probe_coord = neg_xy_motion->velocity_y.v;

                y_step_or_side = 1;
                probe.position.y = pos_x_neg_y_y - probe_coord;
                probe.position.z = position->z.v - probe_coord;
                axis_test = call_callee_8008_c_570_global_800_d_0414_parameter(&probe.position, y_step_or_side);
                axis_test <<= 16;
                axis_test = axis_test < position->x.v;
                axis_test ^= 1;
                if (axis_test != 0) {
                    clamp_x_then_correct_boundaries(position);
                    return;
                }
                correct_boundaries_then_clamp_x(position);
                return;
            }
        }
    }
    {
        ObjectPosition *axis_motion;
        axis_motion = &town_collision_motion;
        if (axis_motion->velocity_x.v != 0) {
            if (axis_motion->velocity_y.v != 0) {
                return;
            }
            clamp_x_then_correct_boundaries(position);
            return;
        }
        if (axis_motion->velocity_y.v == 0) {
            return;
        }

        correct_boundaries_then_clamp_x(position);
    }
}
