#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/data.h"


/* Stops every active effect voice that plays the given note of the given bank and program. */
void audio_stop_matching_effect_voices(s32 bank_program, s32 note_pitch)
{
    s32 combined_flags;
    s32 slot_index;

    combined_flags = 0;
    audio_update_guard = AUDIO_UPDATE_BUSY;

    for (slot_index = 0; slot_index < audio_voice_count; slot_index++) {
        if (audio_voice_records[slot_index].active != 0 &&
            audio_voice_records[slot_index].channel >= AUDIO_CHANNEL_COUNT &&
            audio_voice_records[slot_index].note == (note_pitch >> 8) &&
            audio_voice_records[slot_index].bank_id == (bank_program >> EFFECT_BANK_SHIFT) &&
            audio_voice_records[slot_index].program_id == (bank_program & 0x7F)) {
            combined_flags |= audio_voice_masks[slot_index];
            audio_voice_records[slot_index].active = 0;
            audio_voice_records[slot_index].note = 0;
            sound_apply_indexed_voice_envelope(slot_index, &audio_voice_records[slot_index]);
            SpuSetKey(SPU_OFF, audio_voice_masks[slot_index]);
            sound_apply_indexed_voice_envelope(slot_index, &audio_voice_records[slot_index]);
            SpuSetKey(SPU_OFF, audio_voice_masks[slot_index]);
            combined_flags |= audio_voice_masks[slot_index];
        }
    }

    SpuSetKey(SPU_OFF, combined_flags);
    audio_update_guard = AUDIO_UPDATE_IDLE;
}
