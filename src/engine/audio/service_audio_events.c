#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"

/*
 * Handles flag-triggered events and status checks, then dispatches the state block.
 */
void service_audio_events(void) {
    if (sound_playback_state.flags04 & 0x2) {
        start_pending_selection();
    }

    if (sound_playback_state.flags00 & 0x100) {
        if (get_sequence_play_state() == 3 || update_audio_fade(&sound_sequence_task) == -1) {
            handle_sequence_control_code(0x71);
        }
    }

    update_audio_ramp(&sound_sequence_task);
}
