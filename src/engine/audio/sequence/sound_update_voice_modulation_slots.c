#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"



/*
 * Steps oscillation and ramps for all 16 audio channels, then updates vibrato, tremolo, and pitch
 * for voices whose channel index is below 16.
 */
void sound_update_voice_modulation_slots(void) {
    AudioChannelControl *channel;
    s32 slot;

    for (slot = 0, channel = audio_channel_controls; slot < AUDIO_CHANNEL_COUNT; slot++, channel++) {
        sound_step_bipolar_oscillation(channel);
        sound_step_clamped_signed_ramp(channel);
    }

    for (slot = 0; slot < audio_voice_count; slot++) {
        if (audio_voice_records[slot].channel < AUDIO_CHANNEL_COUNT) {
            audio_update_voice_vibrato(&audio_voice_records[slot]);
            audio_update_voice_tremolo(&audio_voice_records[slot]);
            audio_update_voice_pitch(&audio_voice_records[slot], 0);
        }
    }
}
