#include "engine/graphics/convert_hsv_to_rgb.h"

#include "common.h"

#include "engine/graphics.h"

enum {
    HSV_RED_TO_YELLOW = 0,
    HSV_YELLOW_TO_GREEN = 1,
    HSV_GREEN_TO_CYAN = 2,
    HSV_CYAN_TO_BLUE = 3,
    HSV_BLUE_TO_MAGENTA = 4,
    HSV_MAGENTA_TO_RED = 5
};
enum { HSV_FRACTION_MASK = 0xFF };

/* Converts hue in six 256-step sectors and byte saturation/value to three RGB bytes; returns the output. */
SpriteColor *convert_hsv_to_rgb(u32 hue, s32 saturation, s32 value, SpriteColor *out)
{
    s32 channel_min;
    s32 channel_fall;
    s32 channel_rise;
    s32 sat_byte;
    u32 sector;
    s32 hue_frac;
    s16 channel_max;

    channel_max = value;

    if ((s16)saturation == 0) {
        out->c.r = channel_max;
        out->c.g = channel_max;
        out->c.b = channel_max;
    } else {
        channel_max = (0xFF) & (value);
        sat_byte = saturation & 0xFF;
        channel_min = (channel_max * (0xFF00 - (sat_byte << 8)) + 0x7F80) / 0xFF00;
        hue %= 0x600;
        sector = hue >> 8;
        hue_frac = hue & HSV_FRACTION_MASK;
        channel_fall = (channel_max * (0xFF00 - sat_byte * hue_frac) + 0x7F80) / 0xFF00;
        channel_rise = (channel_max * (0xFF00 - sat_byte * (0x100 - hue_frac)) + 0x7F80) / 0xFF00;

        switch (sector) {
        case HSV_RED_TO_YELLOW:
            out->c.r = channel_max;
            out->c.g = channel_rise;
            out->c.b = channel_min;
            break;
        case HSV_YELLOW_TO_GREEN:
            out->c.r = channel_fall;
            out->c.g = channel_max;
            out->c.b = channel_min;
            break;
        case HSV_GREEN_TO_CYAN:
            out->c.r = channel_min;
            out->c.g = channel_max;
            out->c.b = channel_rise;
            break;
        case HSV_CYAN_TO_BLUE:
            out->c.r = channel_min;
            out->c.g = channel_fall;
            out->c.b = channel_max;
            break;
        case HSV_BLUE_TO_MAGENTA:
            out->c.r = channel_rise;
            out->c.g = channel_min;
            out->c.b = channel_max;
            break;
        case HSV_MAGENTA_TO_RED:
            out->c.r = channel_max;
            out->c.g = channel_min;
            out->c.b = channel_fall;
        }
    }
    return out;
}
