#include "common.h"
#include "shared/entity.h"
#include "sdk/libgte.h"
#include "dungeon/effect/travel/cycle_seven_color_fade.h"
#include "dungeon/effect/mesh.h"

enum { BAND_CHANNEL_MASK = 0xFF };
enum { BAND_BODY_QUADS = 23 };

/* Builds scaled vertices and submits a shaded strip using scratchpad storage. */
s32 draw_shaded_rotating_vertex_strip(ShadedVertexStripRecord *strip) {
    RadialBandQuadScratch *scratch = RADIAL_BAND_SCRATCH;
    Fixed1616 shade;
    s32 segment;
    s32 lower_shade;
    s32 upper_shade;
    u32 upper_color;
    u32 angle_or_color;
    u32 prev_upper_color;
    u32 prev_lower_color;

    shade.v = 0;
    switch (strip->phase) {
    case VERTEX_STRIP_SPIN_UP:
        shade.w.i = strip->phase_ticks * 20;
        break;
    case VERTEX_STRIP_LONG_HOLD:
        shade.w.i = 160;
        break;
    case VERTEX_STRIP_SHORT_HOLD:
        shade.w.i = 160;
        break;
    case VERTEX_STRIP_FADE_OUT:
        shade.w.i = 160 - strip->phase_ticks * 20;
        break;
    default:
        shade.w.i = 0;
        break;
    }
    shade.v /= 29;

    scratch->positions[0].vx = ((rsin(strip->angle[BAND_FIRST_ROW_LAST] + strip->angle_step) >> 4) *
                                strip->radius[BAND_FIRST_ROW_LAST]) << 8;
    scratch->positions[1].vx = ((rsin(strip->angle[BAND_ROW_POINTS] + strip->angle_step) >> 4) *
                                strip->radius[BAND_ROW_POINTS]) << 8;
    scratch->positions[2].vx = ((rsin(strip->angle[0] + strip->angle_step) >> 4) * strip->radius[0]) << 8;
    scratch->positions[0].vy = ((rcos(strip->angle[BAND_FIRST_ROW_LAST] + strip->angle_step) >> 4) *
                                strip->radius[BAND_FIRST_ROW_LAST]) << 8;
    scratch->positions[1].vy = ((rcos(strip->angle[BAND_ROW_POINTS] + strip->angle_step) >> 4) *
                                strip->radius[BAND_ROW_POINTS]) << 8;
    angle_or_color = strip->angle[0] + strip->angle_step;
    scratch->positions[2].vy = ((rcos(angle_or_color) >> 4) * strip->radius[0]) << 8;
    angle_or_color = (((shade.v * 23) >> 16) & BAND_CHANNEL_MASK) * 0x10101;
    prev_upper_color = (((shade.v * 29) >> 16) & BAND_CHANNEL_MASK) * 0x10101;
    scratch->positions[0].vz = strip->height[BAND_FIRST_ROW_LAST] << 16;
    scratch->positions[1].vz = strip->height[BAND_ROW_POINTS] << 16;
    scratch->positions[2].vz = strip->height[0] << 16;
    queue_gouraud_triangle((((shade.v * 24) >> 16) & BAND_CHANNEL_MASK) * 0x10101, angle_or_color, prev_upper_color);
    upper_color = prev_upper_color;
    scratch->positions[3].vx = scratch->positions[2].vx;
    scratch->positions[3].vy = scratch->positions[2].vy;
    scratch->positions[3].vz = scratch->positions[2].vz;
    for (segment = 0; segment < BAND_BODY_QUADS; segment++) {
        s32 scaled_coord;
        s32 saved_upper_color;
        s32 last_trig_value;
        s32 last_scaled_coord;
        s32 prev_z;

        scratch->positions[0].vx = scratch->positions[1].vx;
        scaled_coord = (rsin(strip->angle[segment + BAND_NEXT_ROW_SECOND] + strip->angle_step) >> 4) *
            strip->radius[segment + BAND_NEXT_ROW_SECOND];
        scratch->positions[2].vx = scratch->positions[3].vx;
        scratch->positions[1].vx = scaled_coord << 8;
        scaled_coord = (rsin(strip->angle[segment + 1] + strip->angle_step) >> 4) * strip->radius[segment + 1];
        scratch->positions[0].vy = scratch->positions[1].vy;
        scratch->positions[3].vx = scaled_coord << 8;
        scaled_coord = (rcos(strip->angle[segment + BAND_NEXT_ROW_SECOND] + strip->angle_step) >> 4) *
            strip->radius[segment + BAND_NEXT_ROW_SECOND];
        scratch->positions[2].vy = scratch->positions[3].vy;
        scratch->positions[1].vy = scaled_coord << 8;
        last_trig_value = rcos(strip->angle[segment + 1] + strip->angle_step);

        lower_shade = (22 - segment) * shade.v;
        upper_shade = (28 - segment) * shade.v;
        prev_upper_color = upper_color;
        prev_lower_color = angle_or_color;
        saved_upper_color = prev_upper_color;
        last_scaled_coord = (last_trig_value >> 4) * strip->radius[segment + 1];
        scratch->positions[0].vz = scratch->positions[1].vz;
        angle_or_color = (((lower_shade >> 16) & BAND_CHANNEL_MASK) * 0x10101);
        upper_color = (((upper_shade >> 16) & BAND_CHANNEL_MASK) * 0x10101);
        prev_z = scratch->positions[3].vz;
        scratch->positions[3].vy = last_scaled_coord << 8;
        scratch->positions[1].vz = strip->height[segment + BAND_NEXT_ROW_SECOND] << 16;
        scratch->positions[2].vz = prev_z;
        scratch->positions[3].vz = strip->height[segment + 1] << 16;
        queue_gouraud_textured_quad(prev_lower_color, angle_or_color, saved_upper_color, upper_color);
    }

    scratch->positions[0].vx = scratch->positions[1].vx;
    scratch->positions[1].vx = scratch->positions[3].vx;
    scratch->positions[0].vy = scratch->positions[1].vy;
    scratch->positions[1].vy = scratch->positions[3].vy;
    scratch->positions[0].vz = scratch->positions[1].vz;
    scratch->positions[1].vz = scratch->positions[3].vz;
    queue_gouraud_triangle(angle_or_color, upper_color, prev_upper_color);
    return 0;
}
