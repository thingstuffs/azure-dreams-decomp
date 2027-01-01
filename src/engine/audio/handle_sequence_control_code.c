#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"
#include "shared/audio_commands.h"

/* Stop, pause or resume the sequence. After a stop, a pending selection waits for its bank if necessary. */
void handle_sequence_control_code(u8 code) {
    switch (code) {
    case AUDIO_STOP_SEQUENCE:
        if (sound_playback_state.playback_flags & (SOUND_SEQUENCE_PLAYING | SOUND_SEQUENCE_PAUSED)) {
            sound_sequence_task.fade_level = 0;
            apply_scaled_sound_slot_volume();
            sound_reset_sequence_slot_to_idle(sound_playback_state.sequence_slot);
            sound_free_sequence_slot(sound_playback_state.sequence_slot);
        }
        sound_sequence_task.fade_mode = SOUND_FADE_NONE;
        sound_playback_state.playback_flags &= ~SOUND_SEQUENCE_PLAYING;
        sound_playback_state.playback_flags &= ~SOUND_SEQUENCE_PAUSED;
        sound_playback_state.pending_flags &= ~SOUND_SEQUENCE_WAITS_FOR_BANK;
        if (sound_playback_state.pending_selection != SOUND_SELECTION_NONE) {
            start_pending_selection();
        }
        break;
    case AUDIO_PAUSE_SEQUENCE:
        if (sound_playback_state.playback_flags & SOUND_SEQUENCE_PLAYING) {
            suspend_sequence_slot(sound_playback_state.sequence_slot);
            sound_playback_state.playback_flags =
                (sound_playback_state.playback_flags & ~SOUND_SEQUENCE_PLAYING) | SOUND_SEQUENCE_PAUSED;
        }
        break;
    case AUDIO_RESUME_SEQUENCE:
        if (sound_playback_state.playback_flags & SOUND_SEQUENCE_PAUSED) {
            activate_sequence_slot(sound_playback_state.sequence_slot);
            sound_playback_state.playback_flags =
                (sound_playback_state.playback_flags & ~SOUND_SEQUENCE_PAUSED) | SOUND_SEQUENCE_PLAYING;
        }
        break;
    }
}
