#include "common.h"
#include "sdk/libsnd.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/channel_voice.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/audio/bank_table.h"

/* Starts a channel voice with sample, pitch, envelope, and panned volume settings. */
s16 start_voice_on_channel(s16 channel_arg, s16 bank_arg, s16 program_arg, s16 tone_arg, s16 note_arg, s16 fine_note_arg,
                           s16 left_gain_arg, s16 right_gain_arg)
{
    SpuVoiceAttr_ voice_request;
    u16 program;
    s16 left_gain;
    s16 right_gain;
    s32 channel;
    s16 bank;
    s16 tone;
    SoundBankData *bank_data;
    ProgAtr *program_data;
    VagAtr *tone_data;
    u16 adsr1;
    u16 adsr2;
    s32 note_pitch;
    s32 *voice_id;
    s32 voice_state;
    s16 sample_index;
    s32 sample;
    u16 *sample_sizes;
    u8 *bank_bytes;
    s32 pan;
    s32 pan_total;
    s32 volume;
    s32 left_volume;
    s32 right_volume;
    u8 bank_volume;
    s32 left_scaled;
    s32 right_scaled;
    u8 tone_param;
    channel = channel_arg;
    bank = bank_arg;
    program = program_arg;
    left_gain = left_gain_arg;
    tone = tone_arg;
    right_gain = right_gain_arg;
    audio_update_guard = 1;
    if ((audio_voice_count - 1) < channel) {
        channel = -1;
    }
    if (channel != (-1)) {
        bank_data = audio_bank_slots[bank_arg].source;
        program_data = &bank_data->programs[program_arg];
        note_pitch = (note_arg << 8) + fine_note_arg;
        tone_data = &bank_data->tones[program_arg * 16 + tone_arg];
        if ((note_arg >= tone_data->min) && (tone_data->max >= note_arg)) {
            s32 * voice_ids;

            sound_reset_indexed_voice_envelope(channel);
            voice_ids = audio_voice_masks;
            voice_id = voice_ids + channel;
            do {
                SpuSetKey(SPU_OFF, *voice_id);
                voice_state = SpuGetKeyStatus(*voice_id);
                if (voice_state == SPU_OFF_ENV_ON) {
                    break;
                }
            }
            while (voice_state != SPU_OFF);
            sample = 0;
            left_volume = sample;
            sample_index = tone_data->vag;
            bank_bytes = audio_bank_slots[bank].source;
            sample_sizes = (u16 *)((bank_bytes + (bank_data->header.ps << 9))
                + sizeof(SoundBankData));
            if (sample_index > 0) {
                do {
                    left_volume += *sample_sizes;
                    sample_sizes += 1;
                    sample += 1;
                }
                while (sample < sample_index);
            }
            voice_request.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_VOLMODEL | SPU_VOICE_VOLMODER | SPU_VOICE_NOTE |
                SPU_VOICE_SAMPLE_NOTE | SPU_VOICE_WDSA | SPU_VOICE_ADSR_AMODE | SPU_VOICE_LSAX |
                SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
            voice_request.volmode.left = SPU_VOICE_DIRECT;
            voice_request.volmode.right = SPU_VOICE_DIRECT;
            voice_request.voice = audio_voice_masks[channel];
            left_volume <<= 3;
            voice_request.addr = audio_bank_slots[bank].transfer.spu_address + left_volume;
            adsr1 = tone_data->adsr1;
            voice_request.adsr1 = adsr1;
            audio_voice_records[channel].adsr1 = adsr1;
            adsr2 = tone_data->adsr2;
            voice_request.adsr2 = adsr2;
            audio_voice_records[channel].adsr2 = adsr2;
            if (tone_data->adsr1 & 0x80) {
                voice_request.a_mode = SPU_VOICE_EXPIncN;
            }
            else {
                voice_request.a_mode = SPU_VOICE_LINEARIncN;
            }
            voice_request.loop_addr = voice_request.addr;
            audio_voice_records[channel].center_note = tone_data->center;
            audio_voice_records[channel].center_fine = tone_data->shift;
            audio_voice_records[channel].pitch_bend_down = tone_data->pbmin;
            tone_param = tone_data->pbmax;
            audio_voice_records[channel].index = channel;
            audio_voice_records[channel].program_id = program;
            audio_voice_records[channel].tone_index = tone;
            audio_voice_records[channel].note = note_pitch >> 8;
            audio_voice_records[channel].channel = 0x11;
            audio_voice_records[channel].active = 1;
            audio_voice_records[channel].pitch_bend_up = tone_param;
            audio_voice_records[channel].program_volume = program_data->mvol;
            audio_voice_records[channel].program_pan = program_data->mpan;
            audio_voice_records[channel].tone_volume = tone_data->vol;
            audio_voice_records[channel].tone_pan = tone_data->pan;
            audio_voice_records[channel].bank_id = bank;
            pan_total = (audio_bank_slots[bank].transfer.pan + audio_voice_records[channel].program_pan) + audio_voice_records[channel].tone_pan;
            pan = pan_total - 0x80;
            if (pan < 0) {
                pan = 0;
            }
            if (!(pan < 0x80)) {
                pan = 0x7F;
            }
            audio_voice_records[channel].pan = pan;
            volume = audio_bank_slots[bank].transfer.volume;
            volume = ((volume * audio_voice_records[channel].program_volume) * audio_voice_records[channel].tone_volume) >> 7;
            if (pan >= 0x40) {
                s32 left_weight = 0x40 - (pan & 0x3F);

                right_volume = volume;
                left_volume = (left_weight * (right_volume << 1)) >> 7;
            }
            else {
                left_volume = volume;
                right_volume = (pan * (left_volume << 1)) >> 7;
            }
            bank_volume = audio_bank_slots[bank].transfer.volume;
            left_volume = (left_volume * bank_volume) >> 7;
            right_volume = (right_volume * bank_volume) >> 7;
            left_scaled = left_volume * left_gain;
            right_scaled = right_volume * right_gain;
            audio_voice_records[channel].left_volume = left_scaled >> 7;
            audio_voice_records[channel].right_volume = right_scaled >> 7;
            voice_request.volume.left = audio_voice_records[channel].left_volume;
            voice_request.volume.right = audio_voice_records[channel].right_volume;
            voice_request.note = note_pitch;

            if (tone_data->shift != 0) {
                /* The original reads the centre note of the tone record before this one (bytes -0x1C). */
                voice_request.sample_note = (tone_data[-1].center << 8) | (0x7F - tone_data->shift);
            }
            else {
                voice_request.sample_note = tone_data->shift | (tone_data->center << 8);
            }
            SpuSetKeyOnWithAttr(&voice_request);
            if (tone_data->mode & 4) {
                SpuSetReverbVoice(SPU_ON, audio_voice_masks[channel]);
            }
            else {
                SpuSetReverbVoice(SPU_OFF, audio_voice_masks[channel]);
            }
        }
        else {
            channel = -1;
        }
    }
    audio_update_guard = 0;
    return channel;
}
