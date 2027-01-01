#include "shared/sound_state.h"
#include "common.h"
#include "slus.h"
#include "slus/data.h"

/*
 * Returns the blocking status for the selected mode from flags and pending state.
 * The status block is declared larger than 8 bytes on purpose; without that the access does not match.
 */
s32 read_sound_mode_blocking_status(s32 mode) {
    s32 playback_flags;

    switch (mode) {
    case SOUND_KIND_SEQUENCE:
        playback_flags = sound_playback_state.playback_flags;
        if (playback_flags & SOUND_SEQUENCE_PAUSED) {
            return SOUND_STATUS_PAUSED;
        }
        if (audio_sequence_task_phase == SOUND_FADE_DOWN) {
            return SOUND_STATUS_FADING_OUT;
        }
        if (playback_flags & SOUND_SEQUENCE_PLAYING) {
            return SOUND_STATUS_PLAYING;
        }
        return SOUND_STATUS_IDLE;
    case SOUND_KIND_STREAM:
        if (sound_playback_state.pending_flags & SOUND_STREAM_STARTING) {
            return SOUND_STATUS_STARTING;
        }
        playback_flags = sound_playback_state.playback_flags;
        if (playback_flags & SOUND_STREAM_PAUSED) {
            return SOUND_STATUS_PAUSED;
        }
        if (sound_stream_fade_phase == SOUND_FADE_DOWN) {
            return SOUND_STATUS_FADING_OUT;
        }
        if (playback_flags & SOUND_STREAM_PLAYING) {
            return SOUND_STATUS_PLAYING;
        }
        return SOUND_STATUS_IDLE;
    default:
        return -1;
    }
}
