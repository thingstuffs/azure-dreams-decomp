#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"
#include "shared/audio_commands.h"

/* Services the music sequence: starts one that waited for its bank, stops one that has ended or faded out, and steps
 * the volume ramp. */
void service_audio_events(void) {
    if (sound_playback_state.pending_flags & SOUND_SEQUENCE_WAITS_FOR_BANK) {
        start_pending_selection();
    }

    if (sound_playback_state.playback_flags & SOUND_SEQUENCE_PLAYING) {
        if (get_sequence_play_state() == SEQUENCE_SLOT_ENDED || update_audio_fade(&sound_sequence_task) == -1) {
            handle_sequence_control_code(AUDIO_STOP_SEQUENCE);
        }
    }

    update_audio_ramp(&sound_sequence_task);
}
