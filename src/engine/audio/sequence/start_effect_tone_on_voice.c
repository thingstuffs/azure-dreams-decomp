#include "common.h"
#include "sdk/libsnd.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/channel_voice.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/audio/bank_table.h"

/* Start an effect tone on the requested SPU voice. Return its index or VOICE_SLOT_NONE. */
s16 start_effect_tone_on_voice(s16 voice_arg, s16 bank, s16 program, s16 tone, s16 note, s16 fine_note,
                               s16 left_gain, s16 right_gain) {
    SpuVoiceAttr voice_request;
    s32 voice_index;
    SoundBankData *bank_data;
    ProgAtr *program_data;
    VagAtr *tone_data;
    s32 note_pitch;
    s32 *voice_mask;
    s32 voice_state;
    s16 sample_index;
    s32 sizes_read;
    u16 *sample_sizes;
    u8 *bank_bytes;
    s32 pan;
    s32 pan_total;
    s32 volume;
    s32 sample_offset_or_volume;
    s32 right_volume;
    u8 bank_volume;
    s32 left_scaled;
    s32 right_scaled;
    voice_index = voice_arg;
    audio_update_guard = AUDIO_UPDATE_BUSY;
    if ((audio_voice_count - 1) < voice_index) {
        voice_index = VOICE_SLOT_NONE;
    }
    if (voice_index != (VOICE_SLOT_NONE)) {
        bank_data = audio_bank_slots[bank].source;
        program_data = &bank_data->programs[program];
        note_pitch = (note << 8) + fine_note;
        tone_data = &bank_data->tones[program * VAB_TONES_PER_PROGRAM + tone];
        if ((note >= tone_data->min) && (tone_data->max >= note)) {
            s32 *voice_masks;

            sound_reset_indexed_voice_envelope(voice_index);
            voice_masks = audio_voice_masks;
            voice_mask = voice_masks + voice_index;
            do {
                SpuSetKey(SPU_OFF, *voice_mask);
                voice_state = SpuGetKeyStatus(*voice_mask);
                if (voice_state == SPU_OFF_ENV_ON) {
                    break;
                }
            } while (voice_state != SPU_OFF);
            sizes_read = 0;
            sample_offset_or_volume = sizes_read;
            sample_index = tone_data->vag;
            bank_bytes = audio_bank_slots[bank].source;
            sample_sizes = (u16 *)((bank_bytes + (bank_data->header.ps << VAB_TONE_BLOCK_SHIFT)) +
                                   sizeof(SoundBankData));
            if (sample_index > 0) {
                do {
                    sample_offset_or_volume += *sample_sizes;
                    sample_sizes += 1;
                    sizes_read += 1;
                } while (sizes_read < sample_index);
            }
            voice_request.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_VOLMODEL | SPU_VOICE_VOLMODER |
                                 SPU_VOICE_NOTE | SPU_VOICE_SAMPLE_NOTE | SPU_VOICE_WDSA | SPU_VOICE_ADSR_AMODE |
                                 SPU_VOICE_LSAX | SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
            voice_request.volmode.left = SPU_VOICE_DIRECT;
            voice_request.volmode.right = SPU_VOICE_DIRECT;
            voice_request.voice = audio_voice_masks[voice_index];
            sample_offset_or_volume <<= VAB_SAMPLE_UNIT_SHIFT;
            voice_request.addr = audio_bank_slots[bank].transfer.spu_address + sample_offset_or_volume;
            audio_voice_records[voice_index].adsr1 = voice_request.adsr1 = tone_data->adsr1;
            audio_voice_records[voice_index].adsr2 = voice_request.adsr2 = tone_data->adsr2;

            if (tone_data->adsr1 & VAB_EXP_ATTACK_TEST_BIT) {
                voice_request.a_mode = SPU_VOICE_EXPIncN;
            } else {
                voice_request.a_mode = SPU_VOICE_LINEARIncN;
            }
            voice_request.loop_addr = voice_request.addr;
            audio_voice_records[voice_index].center_note = tone_data->center;
            audio_voice_records[voice_index].center_fine = tone_data->shift;
            audio_voice_records[voice_index].pitch_bend_down = tone_data->pbmin;
            audio_voice_records[voice_index].pitch_bend_up = tone_data->pbmax;
            audio_voice_records[voice_index].index = voice_index;
            audio_voice_records[voice_index].program_id = program;
            audio_voice_records[voice_index].tone_index = tone;
            audio_voice_records[voice_index].note = note_pitch >> 8;
            audio_voice_records[voice_index].channel = VOICE_EFFECT_CHANNEL;
            audio_voice_records[voice_index].slot_state = VOICE_SLOT_IN_USE;
            audio_voice_records[voice_index].program_volume = program_data->mvol;
            audio_voice_records[voice_index].program_pan = program_data->mpan;
            audio_voice_records[voice_index].tone_volume = tone_data->vol;
            audio_voice_records[voice_index].tone_pan = tone_data->pan;
            audio_voice_records[voice_index].bank_id = bank;
            pan_total = (audio_bank_slots[bank].transfer.pan + audio_voice_records[voice_index].program_pan) +
                        audio_voice_records[voice_index].tone_pan;
            pan = pan_total - 0x80;
            if (pan < AUDIO_PAN_MIN) {
                pan = AUDIO_PAN_MIN;
            }
            if (pan >= AUDIO_PAN_LIMIT) {
                pan = AUDIO_PAN_MAX;
            }
            audio_voice_records[voice_index].pan = pan;
            volume = audio_bank_slots[bank].transfer.volume;
            volume = ((volume * audio_voice_records[voice_index].program_volume) *
                      audio_voice_records[voice_index].tone_volume) >>
                     7;
            if (pan >= AUDIO_PAN_CENTER) {
                s32 left_weight = AUDIO_PAN_CENTER - (pan & 0x3F);

                right_volume = volume;
                sample_offset_or_volume = (left_weight * (right_volume << 1)) >> 7;
            } else {
                sample_offset_or_volume = volume;
                right_volume = (pan * (sample_offset_or_volume << 1)) >> 7;
            }
            bank_volume = audio_bank_slots[bank].transfer.volume;
            sample_offset_or_volume = (sample_offset_or_volume * bank_volume) >> 7;
            right_volume = (right_volume * bank_volume) >> 7;
            left_scaled = sample_offset_or_volume * left_gain;
            right_scaled = right_volume * right_gain;
            audio_voice_records[voice_index].left_volume = left_scaled >> 7;
            audio_voice_records[voice_index].right_volume = right_scaled >> 7;
            voice_request.volume.left = audio_voice_records[voice_index].left_volume;
            voice_request.volume.right = audio_voice_records[voice_index].right_volume;
            voice_request.note = note_pitch;

            if (tone_data->shift != 0) {
                /* The original reads the centre note of the tone record before this one (bytes -0x1C). */
                voice_request.sample_note = (tone_data[-1].center << 8) | (SPU_FINE_NOTE_MAX - tone_data->shift);
            } else {
                voice_request.sample_note = tone_data->shift | (tone_data->center << 8);
            }
            SpuSetKeyOnWithAttr(&voice_request);
            if (tone_data->mode & VAB_TONE_REVERB) {
                SpuSetReverbVoice(SPU_ON, audio_voice_masks[voice_index]);
            } else {
                SpuSetReverbVoice(SPU_OFF, audio_voice_masks[voice_index]);
            }
        } else {
            voice_index = VOICE_SLOT_NONE;
        }
    }
    audio_update_guard = AUDIO_UPDATE_IDLE;
    return voice_index;
}
