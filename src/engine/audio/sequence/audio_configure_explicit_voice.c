#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/bank_table.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus.h"
#include "slus/data.h"

/* Initialize a sound voice with the requested volume, pitch, and note. */
s16 audio_configure_explicit_voice(s16 bank_id, s32 voice_id, s16 center_note, unsigned short center_fine, u16 pitch, u16 left_volume,
    u16 right_volume)
{
    SpuVoiceAttr voice_attr;
    s32 key_status;
    audio_update_guard = 1;
    if (bank_id != (-1)) {
        if (voice_id < 0x18) {
            const u8 full_volume = 0x7F;

            sound_reset_indexed_voice_envelope(voice_id);
            do {
                SpuSetKey(SPU_OFF, audio_voice_masks[voice_id]);
                key_status = SpuGetKeyStatus(audio_voice_masks[voice_id]);
            }
            while ((key_status != SPU_OFF_ENV_ON) && (key_status != SPU_OFF));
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
            voice_attr.voice = audio_voice_masks[voice_id];
            voice_attr.addr = audio_bank_slots[bank_id].transfer.spu_address;
            audio_voice_records[voice_id].channel = 0x11;
            audio_voice_records[voice_id].program_volume = full_volume;
            audio_voice_records[voice_id].program_pan = 0x40;
            audio_voice_records[voice_id].tone_volume = full_volume;
            audio_voice_records[voice_id].tone_pan = 0x40;
            audio_voice_records[voice_id].left_volume = left_volume << 7;
            audio_voice_records[voice_id].index = voice_id;
            audio_voice_records[voice_id].active = 1;
            audio_voice_records[voice_id].center_note = center_note;
            audio_voice_records[voice_id].center_fine = center_fine;
            audio_voice_records[voice_id].note = pitch;
            audio_voice_records[voice_id].bank_id = bank_id;
            audio_voice_records[voice_id].right_volume = right_volume << 7;
            voice_attr.volume.left = audio_voice_records[voice_id].left_volume;
            voice_attr.volume.right = audio_voice_records[voice_id].right_volume;
            voice_attr.note = pitch;
            if (center_fine & 0xFFFF) {
                voice_attr.sample_note = ((center_note - 1) << 8) | (0x7F - center_fine);
            }
            else {
                voice_attr.sample_note = center_fine | (center_note << 8);
            }
            SpuSetKeyOnWithAttr(&voice_attr);
        }
    }
    audio_update_guard = 0;
    return voice_id;
}
