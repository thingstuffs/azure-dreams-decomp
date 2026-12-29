#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/spu.h"
/* Reads the left and right volume of an SPU voice; always returns 0. */
s32 get_spu_voice_volume(s16 entry_index, s16 *out_left, s16 *out_right) {
    SpuVoiceAttr request;

    request.mask = 0;
    request.voice = audio_voice_masks[entry_index];
    SpuGetVoiceAttr(&request);
    *out_left = request.volume.left;
    *out_right = request.volume.right;
    return 0;
}
