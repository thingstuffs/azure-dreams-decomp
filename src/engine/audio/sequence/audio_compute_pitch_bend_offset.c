#include "common.h"
#include "engine/audio/sequence.h"


/* Computes a signed 16-bit value using separate scales below and above 0x40. */
s32 audio_compute_pitch_bend_offset(SoundVoiceRecord *scales, u32 level)
{
    s32 result;
    s32 delta;

    if (level < 0x40) {
        if (scales->pitch_bend_down == 0) {
            return 0;
        }
        result = -((scales->pitch_bend_down << 1) * (0x3F - level));
    } else if (level == 0x40) {
        return 0;
    } else {
        s32 positive_result;

        delta = level - 0x40;
        if (scales->pitch_bend_up == 0) {
            return 0;
        }
        positive_result = scales->pitch_bend_up;
        positive_result *= 2;
        positive_result *= delta;
        result = positive_result;
    }
    return (s16)result;
}
