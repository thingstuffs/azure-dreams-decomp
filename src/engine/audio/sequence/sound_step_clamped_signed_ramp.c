#include "common.h"
#include "engine/audio/sequence.h"

/* While a channel has portamento on, steps its pitch slide up or down and stops it at the slide's span. */
void sound_step_clamped_signed_ramp(AudioChannelControl *channel) {
    s32 next_offset;
    s32 lower_limit;
    u16 upper_limit;

    if (channel->portamento_time != 0) {
        if (channel->portamento_rising != GLIDE_DOWN) {
            upper_limit = channel->portamento_span;
            if (((s16)channel->portamento_offset + channel->portamento_step) < upper_limit) {
                channel->portamento_offset += channel->portamento_step;
                return;
            }
            channel->portamento_offset = upper_limit;
            return;
        }
        next_offset = (s16)channel->portamento_offset - channel->portamento_step;
        lower_limit = -channel->portamento_span;
        if (lower_limit < next_offset) {
            channel->portamento_offset -= channel->portamento_step;
            return;
        }
        channel->portamento_offset = lower_limit;
    }
}
