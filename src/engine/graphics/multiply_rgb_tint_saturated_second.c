#include "common.h"
#include "shared/vector.h"
#include "shared/gpu_packets.h"
#include "engine/graphics.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_packets.h"
#include "slus/display_commands.h"


/* Builds a tinted flat or shaded triangle fan for an ellipse or quarter ellipse. */
void *build_elliptical_triangle_fan(SpriteColor *tint_a, SpriteColor *tint_b, POLY_FT4 *primitives,
                                    void *color_data, EllipseFanCommand *style, s32 *out_count, s32 shaded)
{
    ScreenPoint16 edge_pos;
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
    GpuLinkTag *tag;
    PacketColorWords *colors;
    void *field_ptr;
    u8 flags;
    u32 copied_word;

    first_segment = 1;
    template = (ShadedFanTriangle *)primitives;
    shaded_tri = template;
    flat_tri = (FlatFanTriangle *)template;
    radius_x = primitives->x1 - primitives->x0;
    radius_y = primitives->y3 - primitives->y0;
    flags = style->flags;
    if (!(flags & 0x20)) {
        segment_count = 0x10;
        if (flags & 0x10) {
            segment_count = 0x20;
        }
    } else {
        segment_count = 0x40;
    }
    angle_step = 0x1000 / segment_count;
    flags = style->flags;
    if (flags & 0x40) {
        if (flags & 1) {
            first_segment += 0x400;
            center_x = primitives->x0 - radius_x;
        } else {
            center_x = primitives->x0;
        }
        if (style->flags & 2) {
            first_segment += 0x800;
            {
                s32 corner_y = primitives->y0;
                center_y = corner_y - radius_y;
            }
        } else {
            center_y = primitives->y0;
        }
        segment_count = segment_count / 4;
    } else {
        radius_y = radius_y >> 1;
        radius_x = radius_x >> 1;
        center_x = primitives->x0 + radius_x;
        {
            s32 corner_y = primitives->y0;
            center_y = corner_y + radius_y;
        }
    }

    if (radius_x != 0 && radius_y != 0) {
        edge_pos.vx = ((rcos(0) * radius_x) >> 12) + center_x;
        {
            s32 offset_y = (rsin(0) * radius_y) >> 12;
            edge_pos.vy = offset_y + center_y;
        }
        ((POLY_FT4 *)shaded_tri)->x0 = ((s8 *)&style->extent)[0] + center_x;
        ((POLY_FT4 *)shaded_tri)->y0 = ((s8 *)&style->extent)[1] + center_y;
        tag = (GpuLinkTag *)&shaded_tri->tag;
        if (shaded == 0) {
            tag->len = 4;
        } else {
            tag->len = 6;
        }
        field_ptr = &shaded_tri->center_color;
        ((ShadedFanTriangle *)primitives)->center_color = style->center_color;
        multiply_rgb_tint_saturated(field_ptr, tint_a);
        multiply_rgb_tint_saturated(field_ptr, tint_b);
        ((POLY_FT4 *)shaded_tri)->code = style->opcode & 0x7F;
        if (shaded != 0) {
            field_ptr = &shaded_tri->start_color;
            colors = color_data;
            color_data = ++colors;
            shaded_tri->start_color = colors->vertex1_color;
            multiply_rgb_tint_saturated(field_ptr, tint_a);
            multiply_rgb_tint_saturated(field_ptr, tint_b);
            shaded_tri->end_color = shaded_tri->start_color;
            segment = first_segment;
            if (segment <= first_segment + segment_count) {
                do {
                    shaded_tri->tag = template->tag;
                    shaded_tri->center_color = template->center_color;
                    shaded_tri->center = template->center;
                    shaded_tri->start_color = template->start_color;
                    copied_word = template->end_color;
                    shaded_tri->edge_start = *(u32 *)&edge_pos;
                    shaded_tri->end_color = copied_word;
                    edge_pos.vx = ((rcos(segment * angle_step) * radius_x) >> 12) + center_x;
                    {
                        s32 offset_y = (rsin(segment * angle_step) * radius_y) >> 12;
                        edge_pos.vy = offset_y + center_y;
                    }
                    shaded_tri->edge_end = *(u32 *)&edge_pos;
                    segment++;
                    shaded_tri++;
                } while (segment <= first_segment + segment_count);
            }
        } else {
            segment = first_segment;
            if (segment <= first_segment + segment_count) {
                do {
                    flat_tri->tag = template->tag;
                    flat_tri->color = template->center_color;
                    copied_word = template->center;
                    flat_tri->edge_start = *(u32 *)&edge_pos;
                    flat_tri->center = copied_word;
                    edge_pos.vx = ((rcos(segment * angle_step) * radius_x) >> 12) + center_x;
                    {
                        s32 offset_y = (rsin(segment * angle_step) * radius_y) >> 12;
                        edge_pos.vy = offset_y + center_y;
                    }
                    flat_tri->edge_end = *(u32 *)&edge_pos;
                    segment++;
                    flat_tri++;
                } while (segment <= first_segment + segment_count);
            }
        }
        *out_count = segment_count;
    } else {
        if (shaded != 0) {
            colors = color_data;
            color_data = ++colors;
        }
        *out_count = 0;
    }
    return color_data;
}
