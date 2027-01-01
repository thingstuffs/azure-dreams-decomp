/* Shutdown of sequence playback, sound banks and the SPU. */
#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "engine/audio.h"

/* Stops active playback, releases all four channels, and runs audio cleanup. */
void shut_down_audio(void) {
    s16 bank_slot;

    if (sound_playback_state.playback_flags & SOUND_SEQUENCE_PLAYING) {
        handle_sequence_control_code(AUDIO_STOP_SEQUENCE);
    }

    key_off_all_voices(0);

    for (bank_slot = 0; bank_slot < 4; bank_slot++) {
        release_enabled_sound_channel(bank_slot);
    }

    audio_reset_and_release_sequence_banks();
    shut_down_spu_audio();
}

/* Returns 0; no call or pointer to it was found. */
int func_800542A4(void) {
    return 0;
}

/* Reset all voices and sound slots, then shut down the SPU. */
void shut_down_spu_audio(void) {
    audio_reset_all_voices();
    reset_sound_slots();
    SpuQuit();
}
