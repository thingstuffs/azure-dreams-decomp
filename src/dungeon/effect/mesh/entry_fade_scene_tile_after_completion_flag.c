#include "common.h"
#include "shared/entity.h"
#include "sdk/libgte.h"
#include "dungeon/effect/travel/cycle_seven_color_fade.h"
#include "dungeon/effect/mesh.h"

extern void fade_scene_tile_after_completion_flag(s32, s32, s32, s32); /* Unprototyped: retail call passes more arguments than the callee reads */

/* Builds scaled vertices and submits a shaded strip using scratchpad storage. */
s32 draw_shaded_rotating_vertex_strip(ShadedVertexStripRecord *strip) {
    RadialBandQuadScratch *scratch = RADIAL_BAND_SCRATCH;
    Fixed1616 shade;
    s32 segment;
    s32 lower_shade;
    s32 upper_shade;
    u32 upper_color;
    u32 lower_color;
    u32 prev_upper_color;
    u32 prev_lower_color;

    shade.v = 0;
    switch (strip->type) {
    case 0:
        shade.w.i = strip->index * 20;
        break;
    case 1:
        shade.w.i = 160;
        break;
    case 2:
        shade.w.i = 160;
        break;
    case 3:
        shade.w.i = 160 - strip->index * 20;
        break;
    default:
        shade.w.i = 0;
        break;
    }
    shade.v /= 29;

    scratch->positions[0].vx = ((rsin(strip->angle[5] + strip->add) >> 4) * strip->radius[5]) << 8;
    scratch->positions[1].vx = ((rsin(strip->angle[6] + strip->add) >> 4) * strip->radius[6]) << 8;
    scratch->positions[2].vx = ((rsin(strip->angle[0] + strip->add) >> 4) * strip->radius[0]) << 8;
    scratch->positions[0].vy = ((rcos(strip->angle[5] + strip->add) >> 4) * strip->radius[5]) << 8;
    scratch->positions[1].vy = ((rcos(strip->angle[6] + strip->add) >> 4) * strip->radius[6]) << 8;
    lower_color = strip->angle[0] + strip->add;
    scratch->positions[2].vy = ((rcos(lower_color) >> 4) * strip->radius[0]) << 8;
    lower_color = (((shade.v * 23) >> 16) & 0xFF) * 0x10101;
    prev_upper_color = (((shade.v * 29) >> 16) & 0xFF) * 0x10101;
    scratch->positions[0].vz = strip->height[5] << 16;
    scratch->positions[1].vz = strip->height[6] << 16;
    scratch->positions[2].vz = strip->height[0] << 16;
    func_80024770((((shade.v * 24) >> 16) & 0xFF) * 0x10101, lower_color, prev_upper_color);
    upper_color = prev_upper_color;
    scratch->positions[3].vx = scratch->positions[2].vx;
    scratch->positions[3].vy = scratch->positions[2].vy;
    scratch->positions[3].vz = scratch->positions[2].vz;
    for (segment = 0; segment < 23; segment++) {
        s32 scaled_coord;
        s32 saved_upper_color;
        s32 last_trig_value;
        s32 last_scaled_coord;
        s32 prev_z;

        scratch->positions[0].vx = scratch->positions[1].vx;
        scaled_coord = (rsin(strip->angle[segment + 7] + strip->add) >> 4) * strip->radius[segment + 7];
        scratch->positions[2].vx = scratch->positions[3].vx;
        scratch->positions[1].vx = scaled_coord << 8;
        scaled_coord = (rsin(strip->angle[segment + 1] + strip->add) >> 4) * strip->radius[segment + 1];
        scratch->positions[0].vy = scratch->positions[1].vy;
        scratch->positions[3].vx = scaled_coord << 8;
        scaled_coord = (rcos(strip->angle[segment + 7] + strip->add) >> 4) * strip->radius[segment + 7];
        scratch->positions[2].vy = scratch->positions[3].vy;
        scratch->positions[1].vy = scaled_coord << 8;
        last_trig_value = rcos(strip->angle[segment + 1] + strip->add);

        lower_shade = (22 - segment) * shade.v;
        upper_shade = (28 - segment) * shade.v;
        prev_upper_color = upper_color;
        prev_lower_color = lower_color;
        saved_upper_color = prev_upper_color;
        last_scaled_coord = (last_trig_value >> 4) * strip->radius[segment + 1];
        scratch->positions[0].vz = scratch->positions[1].vz;
        lower_color = (((lower_shade >> 16) & 0xff) * 0x10101);
        upper_color = (((upper_shade >> 16) & 0xff) * 0x10101);
        prev_z = scratch->positions[3].vz;
        scratch->positions[3].vy = last_scaled_coord << 8;
        scratch->positions[1].vz = strip->height[segment + 7] << 16;
        scratch->positions[2].vz = prev_z;
        scratch->positions[3].vz = strip->height[segment + 1] << 16;
        fade_scene_tile_after_completion_flag(prev_lower_color, lower_color, saved_upper_color, upper_color);
    }

    scratch->positions[0].vx = scratch->positions[1].vx;
    scratch->positions[1].vx = scratch->positions[3].vx;
    scratch->positions[0].vy = scratch->positions[1].vy;
    scratch->positions[1].vy = scratch->positions[3].vy;
    scratch->positions[0].vz = scratch->positions[1].vz;
    scratch->positions[1].vz = scratch->positions[3].vz;
    func_80024770(lower_color, upper_color, prev_upper_color);
    return 0;
}
