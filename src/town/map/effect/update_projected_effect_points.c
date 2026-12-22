#include "common.h"
#include "sdk/libgte.h"
#include "town/map/animation.h"
#include "town/map/effect.h"
#include "shared/sprite_frame_state.h"
#include "town/map.h"





/* Updates three offset points, their projected coordinates, and phase-based intensities. */
void update_projected_effect_points(TownRingProjection *ring, s32 phase, ObjectPosition *position, SpriteFrameState *sprite) {
    u32 phase_bits;
    s32 offset_phase;
    s32 double_phase;
    s32 y_offset;
    s32 x_offset;
    SVECTOR *start_point;
    s32 *projection_scale;
    s32 *projection_flags;
    SVECTOR *mid_point;
    SVECTOR *end_point;
    u16 z_extent;

    phase_bits = (u32) phase + 0x800;
    offset_phase = (s16)(phase_bits + 0);
    double_phase = offset_phase << 1;
    ring->color.c.r = ((rsin((position->velocity_x.v >> 16) + double_phase) + 0x1000) / 128);
    ring->color.c.g = ((rsin((position->velocity_y.v >> 16) + double_phase) + 0x1000) / 128);
    ring->color.c.b = ((rsin((position->velocity_z.v >> 16) + double_phase) + 0x1000) / 128);
    start_point = &ring->start_point;
    copy_position_integer_parts(start_point, position);
    mid_point = &ring->mid_point;
    copy_position_integer_parts(mid_point, position);
    end_point = &ring->end_point;
    copy_position_integer_parts(end_point, position);
    x_offset = (rsin(offset_phase) * sprite->scale_x) / 4096;
    y_offset = (rcos(offset_phase) * sprite->scale_y) / 4096;
    projection_scale = &ring->projection_scale;
    projection_flags = &ring->projection_flags;
    ring->start_point.vx += x_offset;
    ring->start_point.vy += y_offset;
    ring->depth_index = RotTransPers(start_point, &ring->inner_xy, projection_scale, projection_flags);
    ring->mid_point.vx += x_offset;
    ring->mid_point.vy += y_offset;
    z_extent = sprite->offset_x;
    ring->mid_point.vz += (s16) z_extent / 2;
    ring->depth_index = ((ring->depth_index + RotTransPers(mid_point, &ring->middle_xy,
        projection_scale, projection_flags)) / 2) - 8;
    ring->end_point.vx += x_offset;
    ring->end_point.vy += y_offset;
    ring->end_point.vz = (ring->end_point.vz + sprite->offset_x);
    RotTransPers(end_point, &ring->outer_xy, projection_scale, projection_flags);
}
