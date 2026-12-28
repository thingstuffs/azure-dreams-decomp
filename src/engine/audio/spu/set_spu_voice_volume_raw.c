#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/spu.h"

/* Sets the volumes of one voice. */
s32 set_spu_voice_volume_raw(s16 flags_index, s16 first_value, s16 second_value)
{
    SpuVoiceAttr request;

    request.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    request.voice = audio_voice_masks[flags_index];
    request.volume.left = first_value;
    request.volume.right = second_value;
    SpuSetVoiceAttr(&request);
    return 0;
}
