#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "shared/audio_commands.h"

/* Releases the selected channel and sets its secondary status flag. */
void release_sound_channel_and_mark_pending(s16 channel)
{
    if (channel == 0 && (sound_playback_state.flags00 & SOUND_SEQUENCE_PLAYING)) {
        handle_sequence_control_code(AUDIO_STOP_SEQUENCE);
    }
    release_enabled_sound_channel(channel);
    sound_playback_state.flags04 |= SOUND_BANK_LOAD_PENDING << channel;
}
