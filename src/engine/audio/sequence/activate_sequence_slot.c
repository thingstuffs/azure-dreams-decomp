#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "engine/audio/spu.h"
#include "slus/data.h"

/* Dispatches type-3 requests for active channels and marks the selected slot active. */
void activate_sequence_slot(s16 slot_index)
{
    SpuVoiceAttr_ request;
    s32 channel_index;

    audio_update_guard = 1;
    for (channel_index = 0; channel_index < audio_voice_count; channel_index++) {
        if (audio_voice_records[channel_index].channel < 0x10U && audio_voice_records[channel_index].active != 0) {
            request.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
            request.voice = audio_voice_masks[channel_index];
            request.volume.left = audio_voice_records[channel_index].left_volume;
            request.volume.right = audio_voice_records[channel_index].right_volume;
            apply_spu_voice_attributes(&request);
        }
    }
    audio_sequence_slots[slot_index].state = SEQUENCE_SLOT_PLAYS;
    audio_sequence_active[0] = 1;
    audio_update_guard = 0;
}
