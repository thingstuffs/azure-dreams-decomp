#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/spu.h"

/* Sets the volumes of one voice from two 7-bit values. */
s32 set_spu_voice_volume(s32 voice_index, s32 left_volume, s32 right_volume)
{
    SpuVoiceAttr request;
    s32 voice_mask;

    request.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    voice_mask = audio_voice_masks[(s16)voice_index];
    request.volume.left = (left_volume & 0x7F) << 7;
    request.volume.right = (right_volume & 0x7F) << 7;
    request.voice = voice_mask;

    SpuSetVoiceAttr(&request);

    return 0;
}
