#include "slus/jtbl_8004CECC.h"

#include "common.h"

#include "engine/graphics.h"

/* Converts hue in six 256-step sectors and byte saturation/value to three RGB bytes; returns the output. */
u8 *convert_hsv_to_rgb(u32 hue, s32 saturation, s32 value, u8 *out)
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
        out[0] = channel_max;
        out[1] = channel_max;
        out[2] = channel_max;
    } else {
        channel_max = (0xFF) & (value);
        sat_byte = saturation & 0xFF;
        channel_min = (channel_max * (0xFF00 - (sat_byte << 8)) + 0x7F80) / 0xFF00;
        hue = hue % 0x600;
        sector = hue >> 8;
        hue_frac = hue & 0xFF;
        channel_fall = (channel_max * (0xFF00 - sat_byte * hue_frac) + 0x7F80) / 0xFF00;
        channel_rise = (channel_max * (0xFF00 - sat_byte * (0x100 - hue_frac)) + 0x7F80) / 0xFF00;

        switch (sector) {
        case 0:
            out[0] = channel_max;
            out[1] = channel_rise;
            out[2] = channel_min;
            break;
        case 1:
            out[0] = channel_fall;
            out[1] = channel_max;
            out[2] = channel_min;
            break;
        case 2:
            out[0] = channel_min;
            out[1] = channel_max;
            out[2] = channel_rise;
            break;
        case 3:
            out[0] = channel_min;
            out[1] = channel_fall;
            out[2] = channel_max;
            break;
        case 4:
            out[0] = channel_rise;
            out[1] = channel_min;
            out[2] = channel_max;
            break;
        case 5:
            out[0] = channel_max;
            out[1] = channel_min;
            out[2] = channel_fall;
        }
    }
    return out;
}
