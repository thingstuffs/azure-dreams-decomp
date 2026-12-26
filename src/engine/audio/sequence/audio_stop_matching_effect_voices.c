#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/data.h"


/* Clears matching active indirect-channel slots, redispatches each twice, and applies their combined flags. */
void audio_stop_matching_effect_voices(s32 packed_key, s32 packed_channel)
{
    s32 combined_flags;
    s32 slot_index;

    combined_flags = 0;
    audio_update_guard = 1;

    for (slot_index = 0; slot_index < audio_voice_count; slot_index++) {
        if (audio_voice_records[slot_index].active != 0 && audio_voice_records[slot_index].channel >= 0x10 &&
            audio_voice_records[slot_index].note == (packed_channel >> 8) &&
            audio_voice_records[slot_index].bank_id == (packed_key >> 8) &&
            audio_voice_records[slot_index].program_id == (packed_key & 0x7F)) {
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
    audio_update_guard = 0;
}
