#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "engine/audio/spu.h"
#include "slus/data.h"

/* Gives the active sequence voices their volumes back and marks the slot as playing. */
void activate_sequence_slot(s16 slot_index) {
    SpuVoiceAttr request;
    s32 voice_index;

    audio_update_guard = AUDIO_UPDATE_BUSY;
    for (voice_index = 0; voice_index < audio_voice_count; voice_index++) {
        if (audio_voice_records[voice_index].channel < AUDIO_CHANNEL_COUNT &&
            audio_voice_records[voice_index].slot_state != VOICE_SLOT_FREE) {
            request.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
            request.voice = audio_voice_masks[voice_index];
            request.volume.left = audio_voice_records[voice_index].left_volume;
            request.volume.right = audio_voice_records[voice_index].right_volume;
            SpuSetVoiceAttr(&request);
        }
    }
    audio_sequence_slots[slot_index].state = SEQUENCE_SLOT_PLAYS;
    audio_sequence_active[0] = 1;
    audio_update_guard = AUDIO_UPDATE_IDLE;
}
