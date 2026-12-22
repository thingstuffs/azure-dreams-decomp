#include "common.h"
#include "engine/audio/sequence.h"



/* Steps an enabled value toward its positive or negative limit. */
void sound_step_clamped_signed_ramp(AudioChannelControl *channel) {
    s32 next_value;
    s32 lower_limit;
    u16 upper_limit;

    if (channel->portamento_time != 0) {
        if (channel->portamento_rising != 0) {
            upper_limit = channel->portamento_span;
            if (((s16)channel->portamento_offset + channel->portamento_step) < (s32) upper_limit) {
                channel->portamento_offset = channel->portamento_offset + (u16)channel->portamento_step;
                return;
            }
            channel->portamento_offset = upper_limit;
            return;
        }
        next_value = (s16)channel->portamento_offset - channel->portamento_step;
        lower_limit = -channel->portamento_span;
        if (lower_limit < next_value) {
            channel->portamento_offset = channel->portamento_offset - (u16)channel->portamento_step;
            return;
        }
        channel->portamento_offset = lower_limit;
    }
}
