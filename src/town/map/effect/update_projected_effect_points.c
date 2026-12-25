#include "common.h"
#include "sdk/libgte.h"
#include "town/map/animation.h"
#include "town/map/effect.h"
#include "shared/sprite_frame_state.h"
#include "town/map.h"





/* Updates three offset points, their projected coordinates, and phase-based intensities. */
void update_projected_effect_points(SpriteLinkedScratch *ring, s32 phase, ObjectPosition *position, SpriteFrameState *sprite) {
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
    s16 z_extent;

    phase_bits = phase + 0x800;
    offset_phase = (s16)(phase_bits + 0);
    double_phase = offset_phase << 1;
    ring->ring_color.c.r = ((rsin((position->velocity_x.v >> 16) + double_phase) + 0x1000) / 128);
    ring->ring_color.c.g = ((rsin((position->velocity_y.v >> 16) + double_phase) + 0x1000) / 128);
    ring->ring_color.c.b = ((rsin((position->velocity_z.v >> 16) + double_phase) + 0x1000) / 128);
    start_point = &ring->vertices[0];
    copy_position_integer_parts(start_point, position);
    mid_point = &ring->vertices[1];
    copy_position_integer_parts(mid_point, position);
    end_point = &ring->vertices[2];
    copy_position_integer_parts(end_point, position);
    x_offset = (rsin(offset_phase) * sprite->scale_x) / 4096;
    y_offset = (rcos(offset_phase) * sprite->scale_y) / 4096;
    projection_scale = &ring->depth_cue;
    projection_flags = &ring->gte_flag;
    ring->vertices[0].vx += x_offset;
    ring->vertices[0].vy += y_offset;
    ring->ordering_depth = RotTransPers(start_point, &ring->screen[0].word, projection_scale, projection_flags);
    ring->vertices[1].vx += x_offset;
    ring->vertices[1].vy += y_offset;
    z_extent = sprite->offset_x;
    ring->vertices[1].vz += z_extent / 2;
    ring->ordering_depth = ((ring->ordering_depth + RotTransPers(mid_point, &ring->screen[1].word,
        projection_scale, projection_flags)) / 2) - 8;
    ring->vertices[2].vx += x_offset;
    ring->vertices[2].vy += y_offset;
    ring->vertices[2].vz = (ring->vertices[2].vz + sprite->offset_x);
    RotTransPers(end_point, &ring->outer.word, projection_scale, projection_flags);
}
