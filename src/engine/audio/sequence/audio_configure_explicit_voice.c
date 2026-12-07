#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus.h"
#include "slus/data.h"

typedef struct S_8005C2C0_kind
{
    u8 pad00[0x10];
    s32 field_10;
    u8 pad14[0x1C - 0x14];
}
S_8005C2C0_kind;
extern S_8005C2C0_kind audio_bank_slots;
/* Initialize a sound voice with the requested volume, pitch, and note. */
s16 audio_configure_explicit_voice(s16 sound_id, s32 voice_id, s16 note, unsigned short note_offset, u16 pitch, u16 left_volume,
    u16 right_volume)
{
    SpuVoiceAttr_ voice_attr;
    S_8005C2C0_kind *sounds;
    SoundVoiceRecord *voice_slots;
    SoundVoiceRecord *voice;
    s32 *voice_mask;
    s32 *voice_masks;
    s32 key_status;
    s32 key_off_status;
    s8 full_volume;
    audio_update_guard.value = 1;
    if (sound_id != (-1)) {
        if (voice_id < 0x18) {
            sound_reset_indexed_voice_envelope(voice_id);
            voice_masks = audio_voice_masks;
            voice_mask = &voice_masks[voice_id];
            key_off_status = 2;
            do {
                SpuSetKey(0, *voice_mask);
                key_status = SpuGetKeyStatus(*voice_mask);
            }
            while ((key_status != key_off_status) && (key_status != 0));
            voice_attr.mask = 0x1FFEF;
            voice_attr.a_mode = 1;
            voice_attr.s_mode = 1;
            voice_attr.r_mode = 3;
            voice_attr.ar = 0;
            voice_attr.dr = 0;
            voice_attr.sr = 0;
            voice_attr.rr = 0;
            voice_attr.sl = 0;
            voice_attr.volmode.left = 0;
            voice_attr.volmode.right = 0;
            sounds = &audio_bank_slots;
            voice_slots = audio_voice_records;
            voice_attr.voice = *voice_mask;
            voice_attr.addr = sounds[sound_id].field_10;
            full_volume = 0x7F;
            /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence). */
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
            apply_voice_attributes_and_key_on(&voice_attr);
        }
    }
    audio_update_guard.value = 0;
    return voice_id;
}
