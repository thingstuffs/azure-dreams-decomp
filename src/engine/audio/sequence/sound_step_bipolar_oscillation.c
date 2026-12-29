#include "common.h"
#include "engine/audio/sequence.h"

/* Step the enabled oscillation between its limits, or reset its value to zero. */
void sound_step_bipolar_oscillation(AudioChannelControl *channel) {
    s32 next_offset;
    s32 lower_limit;

    if (channel->modulation != 0) {
        if (channel->vibrato_rising != 0) {
            if ((channel->vibrato_offset + channel->vibrato_step) < channel->vibrato_limit) {
                channel->vibrato_offset += channel->vibrato_step;
                return;
            }
            channel->vibrato_rising = 0;
            channel->vibrato_offset = channel->vibrato_limit;
            return;
        }

        next_offset = channel->vibrato_offset - channel->vibrato_step;
        lower_limit = -channel->vibrato_limit;
        if (lower_limit < next_offset) {
            channel->vibrato_offset -= channel->vibrato_step;
            return;
        }
        channel->vibrato_rising = 1;
        channel->vibrato_offset = -channel->vibrato_limit;
        return;
    }
    channel->vibrato_offset = 0;
}
