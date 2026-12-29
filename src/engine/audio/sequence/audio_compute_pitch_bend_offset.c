#include "common.h"
#include "engine/audio/sequence.h"


/* Computes a signed 16-bit value using separate scales below and above 0x40. */
s32 audio_compute_pitch_bend_offset(SoundVoiceRecord *voice, u32 level)
{
    s32 result;
    s32 delta;

    if (level < PITCH_BEND_CENTER) {
        if (voice->pitch_bend_down == 0) {
            return 0;
        }
        result = -((voice->pitch_bend_down << 1) * (0x3F - level));
    } else if (level == PITCH_BEND_CENTER) {
        return 0;
    } else {
        s32 positive_result;

        delta = level - PITCH_BEND_CENTER;
        if (voice->pitch_bend_up == 0) {
            return 0;
        }
        positive_result = voice->pitch_bend_up;
        positive_result *= 2;
        positive_result *= delta;
        result = positive_result;
    }
    return (s16)result;
}
