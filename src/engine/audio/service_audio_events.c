#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"
#include "shared/audio_commands.h"

/*
 * Handles flag-triggered events and status checks, then dispatches the state block.
 */
void service_audio_events(void) {
    if (sound_playback_state.flags04 & SOUND_SEQUENCE_WAITS_FOR_BANK) {
        start_pending_selection();
    }

    if (sound_playback_state.flags00 & SOUND_SEQUENCE_PLAYING) {
        if (get_sequence_play_state() == SEQUENCE_SLOT_ENDED || update_audio_fade(&sound_sequence_task) == -1) {
            handle_sequence_control_code(AUDIO_STOP_SEQUENCE);
        }
    }

    update_audio_ramp(&sound_sequence_task);
}
