#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"
#include "slus/audio_master_level.h"
#include "engine/audio/bank_table.h"

enum { VOICE_VELOCITY_MASK = 0x7F };

/* Compute voice pan and stereo volumes from channel gains and sound parameters. */
void audio_compute_voice_stereo_volumes(SoundVoiceRecord *voice, AudioChannelControl *channel)
{
    s32 volume;
    SoundSequenceSlot *sequence_slots;
    SoundSequenceSlot *gain_entry;
    SoundBankSlot *banks = audio_bank_slots;
    SoundBankSlot *bank;
    s32 pan_or_product;
    s32 channel_pan;
    s32 product;
    s32 left_volume;
    s32 right_volume;
    s32 scale;
    s32 pan_sum;

    bank = &banks[audio_current_bank_slot];
    pan_sum = bank->transfer.pan + voice->program_pan;
    pan_sum += voice->tone_pan;
    channel_pan = channel->pan;
    pan_sum += channel_pan;
    pan_or_product = pan_sum - 0xC0;
    if (audio_force_center_pan[0] != 0) {
        pan_or_product = 0x40;
    }
    if (pan_or_product < 0) {
        pan_or_product = 0;
    }
    if (pan_or_product >= 0x80) {
        pan_or_product = 0x7F;
    }
    voice->pan = pan_or_product;

    product = bank->transfer.volume * audio_master_level;
    product *= channel->expression;
    product *= channel->volume;
    product = (u32)product >> 0xE;
    product *= voice->program_volume;
    scale = product * voice->tone_volume;
    volume = scale >> 0xE;
    if (pan_or_product >= 0x40) {
        left_volume = volume;
        right_volume = volume;
        scale = 0x40 - (pan_or_product & 0x3F);
        product = right_volume * 2;
        left_volume = (scale * product) >> 7;
    } else {
        s32 doubled_volume;
        left_volume = volume;
        doubled_volume = left_volume * 2;
        right_volume = (pan_or_product * doubled_volume) >> 7;
    }

    sequence_slots = audio_sequence_slots;
    gain_entry = &sequence_slots[audio_current_bank_slot];
    product = left_volume * gain_entry->left_gain;
    scale = gain_entry->right_gain;
    pan_or_product = right_volume * scale;
    left_volume = product >> 7;
    right_volume = pan_or_product >> 7;
    voice->left_volume = (left_volume * (voice->velocity_flags & VOICE_VELOCITY_MASK)) >> 7;
    voice->right_volume = (right_volume * (voice->velocity_flags & VOICE_VELOCITY_MASK)) >> 7;

    if ((u32)channel->volume_squaring >= 0x40) {
        voice->left_volume = (voice->left_volume * voice->left_volume) >> 14;
        voice->right_volume = (voice->right_volume * voice->right_volume) >> 14;
    }
}
