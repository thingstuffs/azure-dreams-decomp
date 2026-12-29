#include "common.h"
#include "shared/entity.h"
#include "town/scene/motion/offset_queries.h"
#include "sdk/libc.h"
#include "town/player.h"
#include "town/player/position.h"

/* Choose the clamp order from the movement signs. For diagonal motion use single-axis probes, then tile offsets or
 * a probe at previous X and Y with Z reduced by the Y displacement. */
void resolve_collision_axis_order(ObjectPosition *position) {
    TownPositionQueryScratch probe;

    if (town_collision_motion.velocity_x.v > 0) {
        if (town_collision_motion.velocity_y.v > 0) {
            s32 x_hit;
            s32 y_hit;
            s32 prior_probe_x_hit;

            probe.position.x = position->x.v - town_collision_motion.velocity_x.v;
            probe.position.y = position->y.v;
            probe.position.z = position->z.v;
            x_hit = position->x.v >= (evaluate_primary_probe_samples(&probe.position, 0) << 16);
            probe.position.x = position->x.v;
            probe.position.y = position->y.v - town_collision_motion.velocity_y.v;
            probe.position.z = position->z.v;
            y_hit = (evaluate_secondary_probe_samples(&probe.position, 0) << 16);
            y_hit = position->y.v < y_hit;
            y_hit ^= 1;
            if (!x_hit && !y_hit) {
                if ((position->x.w.i & 0x3F) < (position->y.w.i & 0x3F)) {
                    clamp_x_then_correct_boundaries(position);
                } else {
                    correct_boundaries_then_clamp_x(position);
                }
                return;
            }
            probe.position.x = position->x.v - town_collision_motion.velocity_x.v;
            probe.position.y = position->y.v - town_collision_motion.velocity_y.v;
            probe.position.z = position->z.v - town_collision_motion.velocity_y.v;
            prior_probe_x_hit = position->x.v >= (evaluate_primary_probe_samples(&probe.position, 0) << 16);
            if (prior_probe_x_hit) {
                clamp_x_then_correct_boundaries(position);
            } else {
                correct_boundaries_then_clamp_x(position);
            }
            return;
        }
        if (town_collision_motion.velocity_y.v < 0) {
            s32 x_hit;
            s32 y_hit;
            s32 prior_probe_x_hit;

            probe.position.x = position->x.v - town_collision_motion.velocity_x.v;
            probe.position.y = position->y.v;
            probe.position.z = position->z.v;
            x_hit = position->x.v >= (evaluate_primary_probe_samples(&probe.position, 1) << 16);
            probe.position.x = position->x.v;
            probe.position.y = position->y.v - town_collision_motion.velocity_y.v;
            probe.position.z = position->z.v;
            y_hit = (evaluate_position_entry_samples(&probe.position, 0) << 16) >= position->y.v;
            if (!x_hit && !y_hit) {
                if ((position->x.w.i & 0x3F) < (abs(position->y.w.i) & 0x3F)) {
                    clamp_x_then_correct_boundaries(position);
                } else {
                    correct_boundaries_then_clamp_x(position);
                }
                return;
            }
            probe.position.x = position->x.v - town_collision_motion.velocity_x.v;
            probe.position.y = position->y.v - town_collision_motion.velocity_y.v;
            probe.position.z = position->z.v - town_collision_motion.velocity_y.v;
            prior_probe_x_hit = position->x.v >= (evaluate_primary_probe_samples(&probe.position, 1) << 16);
            if (prior_probe_x_hit) {
                clamp_x_then_correct_boundaries(position);
            } else {
                correct_boundaries_then_clamp_x(position);
            }
            return;
        }
    }
    if (town_collision_motion.velocity_x.v < 0) {
        if (town_collision_motion.velocity_y.v > 0) {
            s32 x_hit;
            s32 y_hit;
            s32 prior_probe_x_hit;

            probe.position.x = position->x.v - town_collision_motion.velocity_x.v;
            probe.position.y = position->y.v;
            probe.position.z = position->z.v;
            x_hit = (evaluate_probe_adjustment_samples(&probe.position, 0) << 16) >= position->x.v;
            probe.position.x = position->x.v;
            probe.position.y = position->y.v - town_collision_motion.velocity_y.v;
            probe.position.z = position->z.v;
            y_hit = (evaluate_secondary_probe_samples(&probe.position, 1) << 16);
            y_hit = position->y.v < y_hit;
            y_hit ^= 1;
            if (!x_hit && !y_hit) {
                if ((abs(position->x.w.i) & 0x3F) < (position->y.w.i & 0x3F)) {
                    clamp_x_then_correct_boundaries(position);
                } else {
                    correct_boundaries_then_clamp_x(position);
                }
                return;
            }
            probe.position.x = position->x.v - town_collision_motion.velocity_x.v;
            probe.position.y = position->y.v - town_collision_motion.velocity_y.v;
            probe.position.z = position->z.v - town_collision_motion.velocity_y.v;
            prior_probe_x_hit = (evaluate_probe_adjustment_samples(&probe.position, 0) << 16) >= position->x.v;
            if (prior_probe_x_hit) {
                clamp_x_then_correct_boundaries(position);
            } else {
                correct_boundaries_then_clamp_x(position);
            }
            return;
        }
        if (town_collision_motion.velocity_y.v < 0) {
            s32 x_hit;
            s32 y_hit;
            s32 prior_probe_x_hit;

            probe.position.x = position->x.v - town_collision_motion.velocity_x.v;
            probe.position.y = position->y.v;
            probe.position.z = position->z.v;
            x_hit = (evaluate_probe_adjustment_samples(&probe.position, 1) << 16) >= position->x.v;
            probe.position.x = position->x.v;
            probe.position.y = position->y.v - town_collision_motion.velocity_y.v;
            probe.position.z = position->z.v;
            y_hit = (evaluate_position_entry_samples(&probe.position, 1) << 16) >= position->y.v;
            if (!x_hit && !y_hit) {
                if ((abs(position->x.w.i) & 0x3F) < (abs(position->y.w.i) & 0x3F)) {
                    correct_boundaries_then_clamp_x(position);
                } else {
                    clamp_x_then_correct_boundaries(position);
                }
                return;
            }
            probe.position.x = position->x.v - town_collision_motion.velocity_x.v;
            probe.position.y = position->y.v - town_collision_motion.velocity_y.v;
            probe.position.z = position->z.v - town_collision_motion.velocity_y.v;
            prior_probe_x_hit = (evaluate_probe_adjustment_samples(&probe.position, 1) << 16) >= position->x.v;
            if (prior_probe_x_hit) {
                clamp_x_then_correct_boundaries(position);
            } else {
                correct_boundaries_then_clamp_x(position);
            }
            return;
        }
    }
    if (town_collision_motion.velocity_x.v != 0) {
        if (town_collision_motion.velocity_y.v == 0) {
            clamp_x_then_correct_boundaries(position);
        }
        return;
    }
    if (town_collision_motion.velocity_y.v != 0) {
        correct_boundaries_then_clamp_x(position);
    }
}
