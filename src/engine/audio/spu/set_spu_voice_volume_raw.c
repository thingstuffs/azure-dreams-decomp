#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/spu.h"

/* Pass the left and right volumes directly to the SPU without scaling. */
s32 set_spu_voice_volume_raw(s16 voice_index, s16 left_volume, s16 right_volume) {
    SpuVoiceAttr request;

    request.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    request.voice = audio_voice_masks[voice_index];
    request.volume.left = left_volume;
    request.volume.right = right_volume;
    SpuSetVoiceAttr(&request);
    return 0;
}
