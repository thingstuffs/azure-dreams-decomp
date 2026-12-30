#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_effect_views.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte.h"
#include "town/menu.h"
#include "town/menu/fading_triangle_effect.h"
#include "sdk/libgpu_packets.h"

/* Advance the effect lifetime and draw a fading, flickering triangle. */
#include "town/menu_callbacks_api.h"
#include "shared/object_node.h"

void draw_fading_flickering_triangle(FadingTriangleEffectBody *effect) {
    s16 angle;
    s32 base_x;
    u16 base_phase_x;
    u16 base_phase_y;
    s16 ticks_left;
    s16 phase_x;
    s16 phase_y;
    s32 center_x;
    s32 fade_wave;
    s32 wave_x2;
    s32 wave_x4;
    s32 wave_x8;
    s32 wave_y2;
    s32 wave_y4;
    s32 wave_y8;
    s32 biased_wave_y2;
    s32 wave_sum;
    s32 intensity;
    s32 draw_page;
    FlickeringTriangleSpawner *params;
    GpuContext *render_state;
    POLY_G3 *triangle;
    POLY_G4 *slot;
    DR_MODE *draw_packet;

    params = effect->parameters;
    angle = params->angle;
    base_x = (u16)params->base_x;
    base_phase_x = params->camera_x;
    ticks_left = effect->ticks_left - 1;
    base_phase_y = params->camera_y;
    center_x = base_x + effect->center_offset + 160;
    effect->ticks_left = ticks_left;
    phase_x = base_phase_x + effect->phase_x_offset;
    phase_y = base_phase_y + effect->phase_y_offset;

    if (ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    } else {
        render_state = g_game_work.draw_buffer;
        slot = render_state->packetCursor;
        triangle = render_state->packetCursor;
        render_state->packetCursor = slot + 1; /* the original leaves room for a four-corner packet */

        fade_wave = rsin((effect->ticks_left << 11) /
                             effect->fade_period);
        intensity = fade_wave / 16;

        wave_x2 = rsin(phase_x * 2);
        wave_x4 = rsin(phase_x * 4);
        wave_x8 = rsin(phase_x * 8);
        wave_y2 = rsin(phase_y * 2);
        wave_y4 = rsin(phase_y * 4);
        wave_y8 = rsin(phase_y * 8);
        wave_sum = wave_x2 + wave_x4 + wave_x8;
        biased_wave_y2 = wave_y2 + 0x2400;
        wave_sum += biased_wave_y2;
        wave_sum += wave_y4;
        wave_sum += wave_y8;
        wave_sum += 0x2400;

        intensity = (intensity * wave_sum) / 36864;
        intensity =
            (intensity * effect->parameters->intensity_scale) / ONE;
        intensity /= 4;

        triangle->b1 = intensity;
        triangle->g1 = intensity;
        triangle->r1 = intensity;
        triangle->b0 = intensity;
        triangle->g0 = intensity;
        triangle->r0 = intensity;
        triangle->r2 = triangle->g2 = triangle->b2 = 0;
        SetPolyG3(triangle);
        SetSemiTrans(triangle, GPU_SEMITRANS_ON);

        triangle->x0 = center_x - effect->triangle_length / 32;
        triangle->y0 = 0;
        triangle->x1 = center_x + effect->triangle_length / 32;
        triangle->y1 = 0;
        triangle->x2 =
            center_x - (effect->triangle_length * rsin(angle)) / ONE;
        triangle->y2 =
            (effect->triangle_length * rcos(angle)) / ONE;

        render_state = g_game_work.draw_buffer;
        draw_packet = render_state->packetCursor;
        render_state->packetCursor = draw_packet + 1;
        draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 320, 0);
        SetDrawMode(draw_packet, 0, GPU_DITHER_OFF, draw_page & 0xFFFF, NULL);
        AddPrim(&g_game_work.draw_buffer->orderTag[26], draw_packet);

        AddPrim(&g_game_work.draw_buffer->orderTag[26], triangle);

        render_state = g_game_work.draw_buffer;
        draw_packet = render_state->packetCursor;
        render_state->packetCursor = draw_packet + 1;
        draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 320, 0);
        SetDrawMode(draw_packet, 0, GPU_DITHER_OFF, draw_page & 0xFFFF, NULL);
        AddPrim(&g_game_work.draw_buffer->orderTag[26], draw_packet);
    }
}
