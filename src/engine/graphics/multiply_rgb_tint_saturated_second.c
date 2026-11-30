#include "common.h"
#include "shared/vector.h"
#include "engine/graphics.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_packets.h"
#include "slus/display_commands.h"


/* Builds a tinted flat or shaded triangle fan for an ellipse or quarter ellipse. */
void *build_elliptical_triangle_fan(void *tint_a, void *tint_b, void *primitives,
                    void *color_data, void *style, s32 *out_count, s32 shaded)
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
    u32 *template;
    u32 *flat_tri;
    u32 *shaded_tri;
    void *field_ptr;
    u8 flags;
    u32 copied_word;

    first_segment = 1;
    template = primitives;
    shaded_tri = template;
    flat_tri = template;
    radius_x = ((POLY_FT4 *)flat_tri)->x1 - ((POLY_FT4 *)flat_tri)->x0;
    radius_y = ((POLY_FT4 *)flat_tri)->y3 - ((POLY_FT4 *)flat_tri)->y0;
    flags = ((EllipseFanCommand *)style)->flags;
    if (!(flags & 0x20)) {
        segment_count = 0x10;
        if (flags & 0x10) {
            segment_count = 0x20;
        }
    } else {
        segment_count = 0x40;
    }
    angle_step = 0x1000 / segment_count;
    flags = ((EllipseFanCommand *)style)->flags;
    if (flags & 0x40) {
        if (flags & 1) {
            first_segment += 0x400;
            center_x = ((POLY_FT4 *)primitives)->x0 - radius_x;
        } else {
            center_x = ((POLY_FT4 *)primitives)->x0;
        }
        if (((EllipseFanCommand *)style)->flags & 2) {
            first_segment += 0x800;
            {
                s32 corner_y = ((POLY_FT4 *)primitives)->y0;
                center_y = corner_y - radius_y;
            }
        } else {
            center_y = ((POLY_FT4 *)primitives)->y0;
        }
        segment_count = segment_count / 4;
    } else {
        radius_y = radius_y >> 1;
        radius_x = radius_x >> 1;
        center_x = ((POLY_FT4 *)primitives)->x0 + radius_x;
        {
            s32 corner_y = ((POLY_FT4 *)primitives)->y0;
            center_y = corner_y + radius_y;
        }
    }

    if (radius_x != 0 && radius_y != 0) {
        edge_pos.vx = ((rcos(0) * radius_x) >> 12) + center_x;
        {
            s32 offset_y = (rsin(0) * radius_y) >> 12;
            edge_pos.vy = offset_y + center_y;
        }
        ((POLY_FT4 *)shaded_tri)->x0 = ((s8 *)style)[8] + center_x;
        ((POLY_FT4 *)shaded_tri)->y0 = ((s8 *)style)[9] + center_y;
        if (shaded == 0) {
            ((u8 *)shaded_tri)[3] = 4;
        } else {
            ((u8 *)shaded_tri)[3] = 6;
        }
        field_ptr = &shaded_tri[1];
        ((u32 *)primitives)[1] = ((EllipseFanCommand *)style)->center_color;
        multiply_rgb_tint_saturated(field_ptr, tint_a);
        multiply_rgb_tint_saturated(field_ptr, tint_b);
        ((POLY_FT4 *)shaded_tri)->code = ((EllipseFanCommand *)style)->opcode & 0x7F;
        if (shaded != 0) {
            field_ptr = &shaded_tri[3];
            color_data = ((u8 *)color_data + 0xC);
            shaded_tri[3] = *(u32 *)color_data;
            multiply_rgb_tint_saturated(field_ptr, tint_a);
            multiply_rgb_tint_saturated(field_ptr, tint_b);
            shaded_tri[5] = shaded_tri[3];
            segment = first_segment;
            if (segment <= first_segment + segment_count) {
                do {
                    shaded_tri[0] = template[0];
                    shaded_tri[1] = template[1];
                    shaded_tri[2] = template[2];
                    shaded_tri[3] = template[3];
                    copied_word = template[5];
                    shaded_tri[4] = *(u32 *)&edge_pos;
                    shaded_tri[5] = copied_word;
                    edge_pos.vx = ((rcos(segment * angle_step) * radius_x) >> 12) + center_x;
                    {
                        s32 offset_y = (rsin(segment * angle_step) * radius_y) >> 12;
                        edge_pos.vy = offset_y + center_y;
                    }
                    shaded_tri[6] = *(u32 *)&edge_pos;
                    segment++;
                    shaded_tri += 7;
                } while (segment <= first_segment + segment_count);
            }
        } else {
            segment = first_segment;
            if (segment <= first_segment + segment_count) {
                do {
                    flat_tri[0] = template[0];
                    flat_tri[1] = template[1];
                    copied_word = template[2];
                    flat_tri[3] = *(u32 *)&edge_pos;
                    flat_tri[2] = copied_word;
                    edge_pos.vx = ((rcos(segment * angle_step) * radius_x) >> 12) + center_x;
                    {
                        s32 offset_y = (rsin(segment * angle_step) * radius_y) >> 12;
                        edge_pos.vy = offset_y + center_y;
                    }
                    flat_tri[4] = *(u32 *)&edge_pos;
                    segment++;
                    flat_tri += 5;
                } while (segment <= first_segment + segment_count);
            }
        }
        *out_count = segment_count;
    } else {
        if (shaded != 0) {
            color_data = ((u8 *)color_data + 0xC);
        }
        *out_count = 0;
    }
    return color_data;
}
