#include "common.h"
#include "engine/graphics.h"

/* Apply an RGB tint in place with 7-bit scaling and saturation, skipping neutral tint, and return the color pointer. */
void *multiply_rgb_tint_saturated(u8 *color, SpriteColor *tint)
{
    s32 channel_index;
    u8 *color_channel;
    u8 *tint_channel;
    u32 packed_tint;

    packed_tint = tint->word;
    if ((packed_tint << 8) == COLOR_NEUTRAL_SHIFTED) {
        return color;
    }

    color_channel = color;
    tint_channel = &tint->c.r;
    for (channel_index = 0; channel_index < 3;) {
        s32 tinted_channel = (*color_channel * *tint_channel) >> 7;
        if (tinted_channel < 0x100) {
            *color_channel = tinted_channel;
        } else {
            *color_channel = COLOR_CHANNEL_MAX;
        }
        channel_index++;
        color_channel++;
        tint_channel++;
    }

    return color;
}
