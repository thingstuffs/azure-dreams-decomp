#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/spu.h"

/* Reads the left and right volume of an SPU voice as 7-bit values. Returns 0. */
s32 get_spu_voice_volume_7bit(s16 flags_index, s16 *out_first, s16 *out_second)
{
    SpuVoiceAttr request;

    request.mask = 0;
    request.voice = audio_voice_masks[flags_index];
    SpuGetVoiceAttr(&request);
    *out_first = request.volume.left >> 7;
    *out_second = request.volume.right >> 7;
    return 0;
}
