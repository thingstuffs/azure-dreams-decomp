#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "engine/audio.h"

/* Stops active playback, releases all four channels, and runs audio cleanup. */
void stop_audio_playback(void)
{
    s16 channel;

    if (sound_playback_state.flags00 & SOUND_SEQUENCE_PLAYING) {
        handle_sequence_control_code(AUDIO_STOP_SEQUENCE);
    }

    key_off_active_voices(0);

    for (channel = 0; channel < 4; channel++) {
        release_enabled_sound_channel(channel);
    }

    audio_reset_and_release_sequence_banks();
    shut_down_spu_audio();
}
