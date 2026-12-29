#include "common.h"
#include "shared/vector.h"
#include "shared/gpu_packets.h"
#include "engine/graphics.h"
#include "engine/graphics/sprite_scratch.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_packets.h"
#include "slus/display_commands.h"
#include "shared/direction.h"

enum { ELLIPSE_CENTER_Y_MASK = 0xFF00 };


/* segment_count sets the angular resolution of a full ellipse. */
enum EllipseSegments {
    ELLIPSE_DEFAULT_SEGMENTS = 0x10, /* Use the base resolution when neither flag increases the segment count */
    ELLIPSE_MEDIUM_SEGMENTS = 0x20, /* Double the default segment count when the medium resolution flag is set */
    ELLIPSE_FINE_SEGMENTS = 0x40, /* Use the finest full-circle resolution when the high resolution flag is set */
};

/* Builds a tinted flat or shaded triangle fan for an ellipse or quarter ellipse. */
CommandSlot *build_elliptical_triangle_fan(SpriteColor *tint_a, SpriteColor *tint_b, FanPacket *primitives,
                                    CommandSlot *record, EllipseFanCommand *style, s32 *out_count, s32 shaded)
{
    RotatedCorner edge_pos;
    s32 center_x;
    s32 radius_x;
    s32 angle_step;
    s32 first_segment;
    s32 segment;
    s32 center_y;
    s32 segment_count;
    s32 radius_y;
    ShadedFanTriangle *template;
    FlatFanTriangle *flat_tri;
    ShadedFanTriangle *shaded_tri;
    PacketColorWords *colors;
    u8 *packet_color;
    u8 flags;
    u32 end_color;
    u32 center_xy;

    first_segment = 1;
    template = &primitives->shaded;
    shaded_tri = template;
    flat_tri = &primitives->flat;
    radius_x = primitives->quad.x1 - primitives->quad.x0;
    radius_y = primitives->quad.y3 - primitives->quad.y0;
    flags = style->flags;
    if (!(flags & DISPLAY_64_SEGMENTS)) {
        segment_count = ELLIPSE_DEFAULT_SEGMENTS;
        if (flags & DISPLAY_32_SEGMENTS) {
            segment_count = ELLIPSE_MEDIUM_SEGMENTS;
        }
    } else {
        segment_count = ELLIPSE_FINE_SEGMENTS;
    }
    angle_step = ANGLE_FULL_TURN / segment_count;
    flags = style->flags;
    if (flags & DISPLAY_QUARTER_ELLIPSE) {
        if (flags & DISPLAY_MIRROR_X) {
            first_segment += 0x400;
            center_x = primitives->quad.x0 - radius_x;
        } else {
            center_x = primitives->quad.x0;
        }
        if (style->flags & DISPLAY_MIRROR_Y) {
            first_segment += 0x800;
            center_y = primitives->quad.y0 - radius_y;
        } else {
            center_y = primitives->quad.y0;
        }
        segment_count = segment_count / 4;
    } else {
        radius_y = radius_y >> 1;
        radius_x = radius_x >> 1;
        center_x = primitives->quad.x0 + radius_x;
        center_y = primitives->quad.y0 + radius_y;
    }

    if (radius_x != 0 && radius_y != 0) {
        s32 offset_y_2;
        s8 center_offset_y;

        edge_pos.vector.vx = ((rcos(0) * radius_x) >> 12) + center_x;
        offset_y_2 = (rsin(0) * radius_y) >> 12;
        edge_pos.vector.vy = offset_y_2 + center_y;
        shaded_tri->center.parts.x = (s8)style->extent + center_x;
        center_offset_y = (style->extent & ELLIPSE_CENTER_Y_MASK) >> 8;
        shaded_tri->center.parts.y = center_offset_y + center_y;
        if (shaded == FAN_FLAT) {
            setlen(shaded_tri, GPU_POLY_F3_LENGTH);
        } else {
            setlen(shaded_tri, GPU_POLY_G3_LENGTH);
        }
        packet_color = &shaded_tri->center_color.c.r;
        primitives->shaded.center_color.word = style->center_color;
        multiply_rgb_tint_saturated(packet_color, tint_a);
        multiply_rgb_tint_saturated(packet_color, tint_b);
        shaded_tri->center_color.c.cd = style->opcode & DISPLAY_OPCODE_MASK;
        if (shaded != FAN_FLAT) {
            packet_color = &shaded_tri->start_color.c.r;
            record++;
            colors = &record->colors;
            shaded_tri->start_color.word = colors->vertex1_color;
            multiply_rgb_tint_saturated(packet_color, tint_a);
            multiply_rgb_tint_saturated(packet_color, tint_b);
            shaded_tri->end_color = shaded_tri->start_color;
            for (segment = first_segment; segment <= first_segment + segment_count; segment++, shaded_tri++) {
                s32 offset_y;

                shaded_tri->tag = template->tag;
                shaded_tri->center_color = template->center_color;
                shaded_tri->center = template->center;
                shaded_tri->start_color = template->start_color;
                end_color = template->end_color.word;
                shaded_tri->edge_start.word = edge_pos.packed.xy;
                shaded_tri->end_color.word = end_color;
                edge_pos.vector.vx = ((rcos(segment * angle_step) * radius_x) >> 12) + center_x;
                offset_y = (rsin(segment * angle_step) * radius_y) >> 12;
                edge_pos.vector.vy = offset_y + center_y;
                shaded_tri->edge_end.word = edge_pos.packed.xy;
            }
        } else {
            for (segment = first_segment; segment <= first_segment + segment_count; segment++, flat_tri++) {
                s32 offset_y;

                flat_tri->tag = template->tag;
                flat_tri->color = template->center_color;
                center_xy = template->center.word;
                flat_tri->edge_start.word = edge_pos.packed.xy;
                flat_tri->center.word = center_xy;
                edge_pos.vector.vx = ((rcos(segment * angle_step) * radius_x) >> 12) + center_x;
                offset_y = (rsin(segment * angle_step) * radius_y) >> 12;
                edge_pos.vector.vy = offset_y + center_y;
                flat_tri->edge_end.word = edge_pos.packed.xy;
            }
        }
        *out_count = segment_count;
    } else {
        if (shaded != FAN_FLAT) {
            record++;
            colors = &record->colors;
        }
        *out_count = 0;
    }
    return record;
}
