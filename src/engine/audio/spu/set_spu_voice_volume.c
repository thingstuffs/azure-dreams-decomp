#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/spu.h"

/* Sets the volumes of one voice from two 7-bit values. */
s32 set_spu_voice_volume(s32 flag_index, s32 first_value, s32 second_value)
{
    SpuVoiceAttr request;
    s32 flags;

    request.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    flags = audio_voice_masks[(s16)flag_index];
    request.volume.left = (first_value & 0x7F) << 7;
    request.volume.right = (second_value & 0x7F) << 7;
    request.voice = flags;

    SpuSetVoiceAttr(&request);

    return 0;
}
