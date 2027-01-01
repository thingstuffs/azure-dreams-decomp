#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "engine/audio/spu.h"
#include "slus/data.h"

/* Silences the voices of the sequence and pauses its slot. */
void suspend_sequence_slot(s16 slot_index) {
    SpuVoiceAttr request;
    s32 entry_index;

    audio_update_guard = AUDIO_UPDATE_BUSY;
    for (entry_index = 0; entry_index < audio_voice_count; entry_index++) {
        if (audio_voice_records[entry_index].channel < AUDIO_CHANNEL_COUNT &&
            audio_voice_records[entry_index].slot_state != VOICE_SLOT_FREE) {
            request.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
            request.voice = audio_voice_masks[entry_index];
            request.volume.left = 0;
            request.volume.right = 0;
            SpuSetVoiceAttr(&request);
        }
    }
    audio_sequence_slots[slot_index].state = SEQUENCE_SLOT_PAUSED;
    audio_update_guard = AUDIO_UPDATE_IDLE;
    audio_sequence_active[0] = 0;
}
