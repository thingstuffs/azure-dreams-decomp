#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/audio/sequence/channel_and_voice_control.h"

/* Resets the sequence tracks and channels, every voice and the controls of channel 11, and keys all voices off. */
void audio_reset_all_voices(void) {
    AudioChannelControl *channel;
    s32 slot;
    s32 all_voice_mask;
    s32 voice_mask;

    audio_reset_sequence_tracks_and_channels();

    all_voice_mask = 0;
    for (slot = 0; slot < audio_voice_count; slot++) {
        audio_voice_records[slot].index = slot;
        audio_voice_records[slot].slot_state = VOICE_SLOT_FREE;
        audio_voice_records[slot].pan = AUDIO_PAN_CENTER;
        audio_voice_records[slot].last_pitch_bend = PITCH_BEND_CENTER;
        audio_voice_records[slot].pitch_bend = PITCH_BEND_CENTER;
        voice_mask = audio_voice_masks[slot];
        sound_reset_indexed_voice_envelope(slot);
        all_voice_mask |= voice_mask;
        SpuSetKey(SPU_OFF, voice_mask);
    }

    channel = &audio_channel_controls[11];
    channel->volume = AUDIO_LEVEL_MAX;
    channel->pan = AUDIO_PAN_CENTER;
    channel->sustain_hold = SEQUENCE_PEDAL_UP;
    channel->pitch_bend = PITCH_BEND_CENTER;
    channel->expression = AUDIO_LEVEL_MAX;
    channel->f20 = 0x7F;
    channel->f24 = 0x7F;
    channel->modulation = 0;
    channel->f94 = 0;
    channel->portamento_time = 0;
    SpuSetKey(SPU_OFF, all_voice_mask);
}
