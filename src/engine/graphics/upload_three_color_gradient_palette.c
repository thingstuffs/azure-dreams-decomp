#include "common.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus/data.h"

#define GRADIENT_CHANNEL_MASK 0x3E0
#define GRADIENT_SLOT_MASK 0xF

/* color_index divides the gradient palette into two ramps after the blank entry. */
enum GradientBoundary {
    GRADIENT_SECOND_RAMP = 5, /* Switch from start-to-middle to middle-to-end interpolation */
    GRADIENT_COLOR_LIMIT = 9, /* Stop after writing the eight interpolated colors following entry zero */
};

/* Uploads a palette of eight colors that blend from the first color through the second to the third, after an empty
 * entry. The other seven entries sent are not set. */
void upload_three_color_gradient_palette(s32 palette_slot, u8 *rgb_start, u8 *rgb_mid, u8 *rgb_end, s32 blend_row,
                                         s32 semitrans_end) {
    s16 colors[PALETTE_COLORS];
    s32 color_index;
    s32 start_weight;
    s32 red_end;
    s32 red_start;
    s32 green_end;
    s32 green_start, blue_end;
    s32 blue_start;
    s32 packed_color;
    s32 channel_sum;
    s32 weight_scale;
    u8 *weights;

    color_index = 1;
    colors[0] = 0;
    weight_scale = 4;
    weights = &gradient_palette_weights[blend_row * 8];
    while (color_index < GRADIENT_COLOR_LIMIT) {
        packed_color = (color_index < semitrans_end) << 15;
        if (color_index < GRADIENT_SECOND_RAMP) {
            red_end = rgb_mid[0] * weights[color_index - 1];
            start_weight = weight_scale - weights[color_index - 1];
            red_start = rgb_start[0] * start_weight;
            green_end = rgb_mid[1] * weights[color_index - 1];
            green_start = rgb_start[1] * start_weight;
            blue_end = rgb_mid[2] * weights[color_index - 1];
            blue_start = rgb_start[2] * start_weight;
            channel_sum = red_end + red_start;
            packed_color += channel_sum >> 5;
            channel_sum = green_end + green_start;
            packed_color += channel_sum & GRADIENT_CHANNEL_MASK;
            channel_sum = blue_end + blue_start;
            packed_color += (channel_sum & GRADIENT_CHANNEL_MASK) << 5;
        } else {
            red_end = rgb_end[0] * weights[color_index - 1];
            start_weight = weight_scale - weights[color_index - 1];
            red_start = rgb_mid[0] * start_weight;
            green_end = rgb_end[1] * weights[color_index - 1];
            green_start = rgb_mid[1] * start_weight;
            blue_end = rgb_end[2] * weights[color_index - 1];
            blue_start = rgb_mid[2] * start_weight;
            channel_sum = red_end + red_start;
            packed_color += channel_sum >> 5;
            channel_sum = green_end + green_start;
            packed_color += channel_sum & GRADIENT_CHANNEL_MASK;
            channel_sum = blue_end + blue_start;
            packed_color += (channel_sum & GRADIENT_CHANNEL_MASK) << 5;
        }
        colors[color_index] = packed_color;
        color_index++;
    }
    upload_vram_row_and_cache(colors, (palette_slot & GRADIENT_SLOT_MASK) | CLUT_ID(0, 500), 1, PALETTES_NOT_KEPT);
    DrawSync(GPU_SYNC_WAIT);
}
