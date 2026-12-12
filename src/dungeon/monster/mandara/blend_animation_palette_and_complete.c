#include "records/Rec_D_80080000.h"
#include "common.h"
#include "sdk/libgpu.h"
#include "dungeon/monster/mandara.h"
#include "shared/object_node.h"

/* Blend palette colors for the current animation frame and flag completion. */
void blend_animation_palette_and_complete(MandaraEntryEffectBody *effect)
{
    /* Four rectangle halfwords and 256 colors precede the three sample pairs. */
    enum { RED_SAMPLES = 0x104, GREEN_SAMPLES = 0x108, BLUE_SAMPLES = 0x10C };
    s16 buffer[270];
    s16 *buffer_base;
    register u16 *color_ptr;
    register s32 channel_pair;
    s16 *samples;
    register s32 blend_frame;
    register s32 blend_scale;
    s32 palette_row;
    register s32 palette_index;
    register s32 sample_count;
    s32 column;
    register s32 sample_index;
    register s32 sample_offset;
    register u16 packed_color;
    register u16 result_color;
    register u16 next_frame;
    register u16 frame;
    register Rec_D_80080000 *flags_page;

    next_frame = effect->frame + 1;
    effect->frame = next_frame;
    if (effect->duration < (s16)next_frame) {
        flags_page = (Rec_D_80080000 *)0x80080000;
        NODE_HEADER(effect)->flags |= 0x8000;
        flags_page->unk_14A0 |= 0x8000;
        return;
    }

    flags_page = (Rec_D_80080000 *)0x80080000;

    StoreImage(&effect->source_rect, &buffer[4]);
    buffer[0] = 0x340;
    buffer[2] = 0x80;
    buffer[3] = 2;
    if (effect->mode == 0) {
        buffer[1] = 0x100;
        blend_frame = effect->frame;
    } else {
        buffer[1] = 0x102;
        column = effect->duration;
        frame = effect->frame;
        blend_frame = (u16)column - frame;
    }
    DrawSync(0);

    palette_row = 12;
    buffer_base = buffer;
    blend_scale = blend_frame;
    blend_scale = (s16)blend_scale;
    column = 15;
    do {
        palette_index = (palette_row << 4) + 15;
        do {
            sample_count = 0;
            channel_pair = (s32)buffer_base;
            sample_index = palette_index;
            sample_offset = sample_index << 1;
            sample_index += 0x30;
            packed_color = *(u16 *)(u32)(sample_offset + (u32)(s8 *)buffer_base + 8);
unpack_pair:
            sample_count++;
            samples = (s16 *)channel_pair;
            samples[RED_SAMPLES] = packed_color & 0x1F;
            samples[GREEN_SAMPLES] = ((packed_color << 16) >> 21) & 0x1F;
            samples[BLUE_SAMPLES] = ((packed_color << 16) >> 26) & 0x1F;
            channel_pair += 2;
            if (sample_count < 2) {
                sample_offset = sample_index << 1;
                sample_index += 0x30;
                packed_color = *(u16 *)(u32)(sample_offset + (u32)(s8 *)buffer_base + 8);
                goto unpack_pair;
            }

            channel_pair = effect->duration;
            channel_pair = ((buffer[RED_SAMPLES + 1] - buffer[RED_SAMPLES]) * blend_scale) / channel_pair;
            buffer[RED_SAMPLES] = (u16)buffer[RED_SAMPLES] + channel_pair;
            buffer[GREEN_SAMPLES] = (u16)buffer[GREEN_SAMPLES] +
                ((buffer[GREEN_SAMPLES + 1] - buffer[GREEN_SAMPLES]) * blend_scale) / effect->duration;
            {
                s32 blue_step;
                s32 pixel_offset;

                blue_step = ((buffer[BLUE_SAMPLES + 1] - buffer[BLUE_SAMPLES]) * blend_scale) /
                    effect->duration;
                pixel_offset = palette_index << 1;
                palette_index--;
                buffer[BLUE_SAMPLES] = (u16)buffer[BLUE_SAMPLES] + blue_step;
                color_ptr = (u16 *)(u32)(pixel_offset + (u32)(s8 *)buffer_base);
                sample_index = color_ptr[4];
                result_color = (u16)sample_index;
                column--;
                result_color &= 0x8000;
                color_ptr[4] = result_color;
                {
                    s16 red;
                    s32 green;
                    s32 blue;

                    blue = (u16)buffer[BLUE_SAMPLES];
                    green = (u16)buffer[GREEN_SAMPLES];
                    red = (u16)buffer[RED_SAMPLES];
                    blue <<= 10;
                    green <<= 5;
                    blue += green;
                    red += blue;
                    result_color += red;
                    color_ptr[4] = result_color;
                }
            }
        } while (column >= 0);
        palette_row -= 4;
        column = 15;
    } while (palette_row >= 0);

    LoadImage(buffer, &buffer[4]);
    DrawSync(0);
}
