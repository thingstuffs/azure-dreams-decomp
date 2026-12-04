#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"
#include "slus/audio_master_level.h"



typedef struct {
    u8 pad00[0x18];
    u8 unk18;
    u8 pad19[2];
    u8 unk1B;
} S_800561D8_D80086A40;



extern S_800561D8_D80086A40 audio_bank_slots[16];

/* Compute voice pan and stereo volumes from channel gains and sound parameters. */
void audio_compute_voice_stereo_volumes(SoundVoiceRecord *voice_arg, AudioChannelControl *sound_params)
{
    SoundVoiceRecord *voice = voice_arg;
    S_800561D8_D80086A40 *channels = audio_bank_slots;
    S_800561D8_D80086A40 *channel;
    s32 pan_value;
    s32 pan_value_2;
    s32 product;
    s32 left_volume;
    s32 right_volume;
    s32 scale;
    s32 pan_sum;

    channel = &channels[((s32)(audio_current_bank_slot[0]))];
    pan_sum = channel->unk1B + voice->program_pan;
    pan_sum += voice->tone_pan;
    pan_value_2 = sound_params->unk_04;
    pan_sum += pan_value_2;
    pan_value = pan_sum - 0xC0;
    if (audio_force_center_pan[0] != 0) {
        pan_value = 0x40;
    }
    if (pan_value < 0) {
        pan_value = 0;
    }
    if (pan_value >= 0x80) {
        pan_value = 0x7F;
    }
    voice->unk_18 = pan_value;

    product = channel->unk18 * audio_master_level.f0;
    product *= sound_params->unk_14;
    product *= sound_params->unk_0C;
    product = (u32)product >> 0xE;
    product *= voice->program_volume;
    scale = product * voice->tone_volume;
    {
        s32 volume;
        volume = scale >> 0xE;
        if (pan_value >= 0x40) {
            left_volume = volume;
            right_volume = volume;
            product = pan_value & 0x3F;
            scale = 0x40 - product;
            product = right_volume * 2;
            left_volume = (scale * product) >> 7;
        } else {
            s32 doubled_volume;
            left_volume = volume;
            doubled_volume = left_volume * 2;
            right_volume = (pan_value * doubled_volume) >> 7;
        }
    }

    {
        SoundSequenceSlot *channel_gains = audio_sequence_slots;
        SoundSequenceSlot *gain_entry;
        gain_entry = &channel_gains[((s32)(audio_current_bank_slot[0]))];
        product = left_volume * (s16)gain_entry->left_gain;
        scale = (s16)gain_entry->right_gain;
        pan_value = right_volume * scale;
        left_volume = product >> 7;
        right_volume = pan_value >> 7;
        voice->left_volume = (u16)((left_volume * (voice->velocity_flags & 0x7F)) >> 7);
        voice->right_volume = (u16)((right_volume * (voice->velocity_flags & 0x7F)) >> 7);
    }

    if (((u32)sound_params->unk_2C) >= 0x40) {
        voice->left_volume = (u16)((voice->left_volume * voice->left_volume) >> 14);
        voice->right_volume = (u16)((voice->right_volume * voice->right_volume) >> 14);
    }
}
