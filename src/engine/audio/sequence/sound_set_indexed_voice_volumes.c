#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"

/* Apply the left and right volumes with both volume modes cleared. */
void sound_set_indexed_voice_volumes(s32 voice_index, s32 left_volume, s32 right_volume) {
    SpuVoiceAttr *record = &audio_voice_request;
    s32 voice_mask;

    record->mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_VOLMODEL | SPU_VOICE_VOLMODER;
    voice_mask = audio_voice_masks[voice_index];
    record->volume.left = left_volume;
    record->volume.right = right_volume;
    record->volmode.left = SPU_VOICE_DIRECT;
    record->volmode.right = SPU_VOICE_DIRECT;
    record->voice = voice_mask;
    SpuSetVoiceAttr(record);
}
