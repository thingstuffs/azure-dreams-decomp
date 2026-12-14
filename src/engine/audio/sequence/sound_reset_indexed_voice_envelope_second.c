#include "common.h"
#include "sdk/libsnd.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/audio/bank_table.h"

/* Allocates and configures voices for program tones matching the requested note. */
void start_sound_effect_program_voices(s32 bank_program, s32 note_pitch, u16 left_gain, u16 right_gain, s32 force_effect)
{
    SpuVoiceAttr_ voice_req;
    u16 left_scale;
    u16 right_scale;
    s32 note;
    s32 used_programs;
    SoundBankData *bank_data;
    SoundBankData *bank_header;
    ProgAtr *program;
    VagAtr *tone;
    s32 bank_id;
    s32 program_id;
    s32 voice_slot;
    s32 tone_id;
    s32 entry_index;
    u8 *program_cursor;
    s32 voice_status;
    s32 sample_offset;
    s32 sample_id;
    u16 *sample_sizes;
    u8 *bank_bytes;
    s32 pan;
    s32 volume;
    s32 left_volume;
    s32 right_volume;
    u16 adsr1;
    u16 adsr2;
    s32 scaled_left;
    s32 scaled_right;
    s32 bank_index;
    entry_index = 0;
    used_programs = 0;
    program_id = bank_program & 0x7F;
    bank_index = bank_program >> 8;
    audio_update_guard.value = 1;
    left_scale = left_gain;
    right_scale = right_gain;
    bank_header = audio_bank_slots[(s16) bank_index].source;
    bank_id = bank_index;
    bank_data = bank_header;
    if (program_id != 0) {
        /* Count populated programs by the leading tone count after the header. */
        program_cursor = (u8 *)bank_header;
        do {
            if (program_cursor[sizeof(VabHdr)] != 0) {
                used_programs += 1;
            }
            program_cursor += sizeof(ProgAtr);
            entry_index += 1;
        }
        while (entry_index < program_id);
    }

    tone_id = 0;
    program = &bank_data->programs[program_id];
    note = note_pitch >> 8;
    if (program->tones == 0) {
        audio_update_guard.value = 0;
        return;
    }
    do {
        tone = &bank_data->tones[used_programs * 16 + tone_id];
        if ((note >= ((s32) tone->min)) && (((s32) tone->max) >= note)) {
            voice_slot = 0;
            while (1) {
                if (SpuGetKeyStatus(audio_voice_masks[voice_slot]) == 0) {
                    break;
                }
                voice_slot += 1;
                if ((audio_voice_count[0] - 1) < voice_slot) {
                    voice_slot = -1;
                    break;
                }
            }

            if (voice_slot == (-1)) {
                voice_slot = 0;
                while (1) {
                    if (audio_voice_records[voice_slot].active == 0) {
                        break;
                    }
                    voice_slot += 1;
                    if ((audio_voice_count[0] - 1) < voice_slot) {
                        voice_slot = -1;
                        break;
                    }
                }

            }
            if (voice_slot != (-1)) {
                sound_reset_indexed_voice_envelope(voice_slot);
                do {
                    SpuSetKey(0, audio_voice_masks[voice_slot]);
                    voice_status = SpuGetKeyStatus(audio_voice_masks[voice_slot]);
                }
                while ((voice_status != 2) && (voice_status != 0));
                entry_index = 0;
                sample_offset = 0;
                bank_bytes = audio_bank_slots[(s16) bank_id].source;
                sample_sizes = (u16 *)((bank_bytes + (bank_header->header.ps << 9))
                    + sizeof(SoundBankData));
                sample_id = tone->vag;
                if (sample_id > 0) {
                    do {
                        sample_offset += *sample_sizes;
                        sample_sizes += 1;
                        entry_index += 1;
                    }
                    while (entry_index < sample_id);
                }
                sample_offset <<= 3;
                voice_req.mask = 0x701EF;
                voice_req.volmode.left = 0;
                voice_req.volmode.right = 0;
                voice_req.voice = audio_voice_masks[voice_slot];
                voice_req.addr = audio_bank_slots[(s16) bank_id].transfer.spu_address + sample_offset;
                adsr1 = tone->adsr1;
                voice_req.adsr1 = adsr1;
                audio_voice_records[voice_slot].adsr1 = adsr1;
                adsr2 = tone->adsr2;
                voice_req.adsr2 = adsr2;
                audio_voice_records[voice_slot].adsr2 = adsr2;
                if (tone->adsr1 & 0x80) {
                    voice_req.a_mode = 5;
                }
                else {
                    voice_req.a_mode = 1;
                }
                voice_req.loop_addr = voice_req.addr;
                audio_voice_records[voice_slot].center_note = tone->center;
                audio_voice_records[voice_slot].center_fine = tone->shift;
                audio_voice_records[voice_slot].pitch_bend_down = tone->pbmin;
                audio_voice_records[voice_slot].pitch_bend_up = tone->pbmax;
                audio_voice_records[voice_slot].index = voice_slot;
                audio_voice_records[voice_slot].program_id = program_id;
                audio_voice_records[voice_slot].unk_08 = tone_id;
                audio_voice_records[voice_slot].note = note_pitch >> 8;
                audio_voice_records[voice_slot].channel = 0x11;
                audio_voice_records[voice_slot].active = 1;
                audio_voice_records[voice_slot].program_volume = program->mvol;
                audio_voice_records[voice_slot].program_pan = program->mpan;
                audio_voice_records[voice_slot].tone_volume = tone->vol;
                audio_voice_records[voice_slot].tone_pan = tone->pan;
                audio_voice_records[voice_slot].bank_id = bank_id;
                pan = ((audio_bank_slots[(s16) bank_id].transfer.pan + audio_voice_records[voice_slot].program_pan) + audio_voice_records[voice_slot].tone_pan)
                - 0x80;
                if (pan < 0) {
                    pan = 0;
                }
                if (pan >= 0x80) {
                    pan = 0x7F;
                }
                audio_voice_records[voice_slot].unk_18 = pan;
                volume =
                    ((audio_bank_slots[(s16) bank_id].transfer.volume * audio_voice_records[voice_slot].program_volume) * audio_voice_records[voice_slot].tone_volume)
                >> 7;
                if (pan >= 0x40) {
                    right_volume = volume;
                    left_volume = ((0x40 - (pan & 0x3F)) * (right_volume << 1)) >> 7;
                }
                else {
                    left_volume = volume;
                    right_volume = (pan * (left_volume << 1)) >> 7;
                }
                left_volume = (left_volume * audio_bank_slots[(s16) bank_id].transfer.volume) >> 7;
                right_volume = (right_volume * audio_bank_slots[(s16) bank_id].transfer.volume) >> 7;
                scaled_left = left_volume * left_scale;
                scaled_right = right_volume * right_scale;
                audio_voice_records[voice_slot].left_volume = scaled_left >> 7;
                audio_voice_records[voice_slot].right_volume = scaled_right >> 7;
                voice_req.volume.left = (u16) audio_voice_records[voice_slot].left_volume;
                voice_req.volume.right = audio_voice_records[voice_slot].right_volume;
                voice_req.note = note_pitch;
                if (tone->shift != 0) {
                    voice_req.sample_note = ((tone->center - 1) << 8) | (0x7F - tone->shift);
                }
                else {
                    voice_req.sample_note = (tone->center << 8) | tone->shift;
                }
                apply_voice_attributes_and_key_on(&voice_req);
                if ((tone->mode & 4) || (force_effect != 0)) {
                    set_reverb_voice_mask(1, audio_voice_masks[voice_slot]);
                }
                else {
                    set_reverb_voice_mask(0, audio_voice_masks[voice_slot]);
                }
            }
        }
        tone_id += 1;
    }
    while (tone_id < ((s32) program->tones));
    audio_update_guard.value = 0;
}
