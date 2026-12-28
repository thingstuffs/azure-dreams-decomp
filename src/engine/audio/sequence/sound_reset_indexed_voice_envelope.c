#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"

/* Zeroes both envelope words of a voice. The exponential attack mode it also passes has no effect, as the mask asks
 * for no attack rate. */
void sound_reset_indexed_voice_envelope(s32 request_index) {
    s32 request_value;

    audio_voice_request.mask = SPU_VOICE_ADSR_AMODE | SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
    request_value = audio_voice_masks[request_index];
    audio_voice_request.adsr1 = 0;
    audio_voice_request.adsr2 = 0;
    audio_voice_request.a_mode = SPU_VOICE_EXPIncN;
    audio_voice_request.voice = request_value;
    SpuSetVoiceAttr(&audio_voice_request);
}
