#include "common.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "engine/audio.h"

/* Keys off the voices and resets the reverb: turns it off, clears its work area and turns it on again. */
void key_off_voices_and_reset_reverb(void) {
    flush_pending_sound_voice_flags();
    key_off_all_voices(0);
    audio_disable_reverb();
    SpuClearReverbWorkArea(SPU_REV_MODE_STUDIO_C);
    enable_spu_reverb();
}
