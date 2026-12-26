#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/bank_table.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus.h"
#include "slus/data.h"

/* Initialize a sound voice with the requested volume, pitch, and note. */
s16 audio_configure_explicit_voice(s16 sound_id, s32 voice_id, s16 note, unsigned short note_offset, u16 pitch, u16 left_volume,
    u16 right_volume)
{
    SpuVoiceAttr_ voice_attr;
    SoundBankSlot *sounds;
    SoundVoiceRecord *voice_slots;
    SoundVoiceRecord *voice;
    s32 *voice_mask;
    s32 *voice_masks;
    s32 key_status;
    s32 key_off_status;
    s8 full_volume;
    audio_update_guard = 1;
    if (sound_id != (-1)) {
        if (voice_id < 0x18) {
            sound_reset_indexed_voice_envelope(voice_id);
            voice_masks = audio_voice_masks;
            voice_mask = &voice_masks[voice_id];
            key_off_status = SPU_OFF_ENV_ON;
            do {
                SpuSetKey(SPU_OFF, *voice_mask);
                key_status = SpuGetKeyStatus(*voice_mask);
            }
            while ((key_status != key_off_status) && (key_status != SPU_OFF));
            voice_attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_VOLMODEL | SPU_VOICE_VOLMODER | SPU_VOICE_NOTE |
                SPU_VOICE_SAMPLE_NOTE | SPU_VOICE_WDSA | SPU_VOICE_ADSR_AMODE | SPU_VOICE_ADSR_SMODE |
                SPU_VOICE_ADSR_RMODE | SPU_VOICE_ADSR_AR | SPU_VOICE_ADSR_DR | SPU_VOICE_ADSR_SR |
                SPU_VOICE_ADSR_RR | SPU_VOICE_ADSR_SL | SPU_VOICE_LSAX;
            voice_attr.a_mode = SPU_VOICE_LINEARIncN;
            voice_attr.s_mode = SPU_VOICE_LINEARIncN;
            voice_attr.r_mode = SPU_VOICE_LINEARDecN;
            voice_attr.ar = 0;
            voice_attr.dr = 0;
            voice_attr.sr = 0;
            voice_attr.rr = 0;
            voice_attr.sl = 0;
            voice_attr.volmode.left = SPU_VOICE_DIRECT;
            voice_attr.volmode.right = SPU_VOICE_DIRECT;
            sounds = audio_bank_slots;
            voice_slots = audio_voice_records;
            voice_attr.voice = *voice_mask;
            voice_attr.addr = sounds[sound_id].transfer.spu_address;
            full_volume = 0x7F;
            /* BYTES: the loop that runs once keeps these statements in the original order; without it they change order. */
            do {
                voice = &voice_slots[voice_id];
            } while (0);
            voice->channel = 0x11;
            voice->program_pan = 0x40;
            voice->tone_pan = 0x40;
            voice->program_volume = full_volume;
            voice->tone_volume = full_volume;
            voice->left_volume = left_volume << 7;
            voice->index = voice_id;
            voice->active = 1;
            voice->center_note = note;
            voice->center_fine = note_offset;
            voice->note = pitch;
            voice->bank_id = sound_id;
            voice->right_volume = right_volume << 7;
            voice_attr.volume.left = voice->left_volume;
            voice_attr.volume.right = voice->right_volume;
            voice_attr.note = pitch;
            if (note_offset & 0xFFFF) {
                voice_attr.sample_note = ((note - 1) << 8) | (0x7F - note_offset);
            }
            else {
                voice_attr.sample_note = note_offset | (note << 8);
            }
            SpuSetKeyOnWithAttr(&voice_attr);
        }
    }
    audio_update_guard = 0;
    return voice_id;
}
