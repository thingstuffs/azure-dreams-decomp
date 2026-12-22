#include "common.h"
#include "engine/audio/sequence.h"


/* manual g1 strike 2: order the negative-direction compare like retail */

/* Step the enabled oscillation between its limits, or reset its value to zero. */
void sound_step_bipolar_oscillation(AudioChannelControl *channel) {
    s32 next_value;
    s32 lower_limit;

    if (channel->vibrato_rate != 0) {
        if (channel->vibrato_rising != 0) {
            if ((channel->vibrato_offset + channel->vibrato_step) < channel->vibrato_limit) {
                channel->vibrato_offset = (u16)channel->vibrato_offset + (u16)channel->vibrato_step;
                return;
            }
            channel->vibrato_rising = 0;
            channel->vibrato_offset = channel->vibrato_limit;
            return;
        }

        next_value = channel->vibrato_offset - channel->vibrato_step;
        lower_limit = -channel->vibrato_limit;
        if (lower_limit < next_value) {
            channel->vibrato_offset = (u16)channel->vibrato_offset - (u16)channel->vibrato_step;
            return;
        }
        channel->vibrato_rising = 1;
        channel->vibrato_offset = -((s16)(u16)channel->vibrato_limit);
        return;
    }
    channel->vibrato_offset = 0;
}
