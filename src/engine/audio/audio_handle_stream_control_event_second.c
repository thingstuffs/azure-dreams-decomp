#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "shared/audio_commands.h"

/* Updates the CD cue task and commits the countdown when its ramp completes. */
void update_cd_stream_ramp_and_completion(void) {
    if (sound_playback_state.flags04 & SOUND_STREAM_STARTING) {
        update_cd_stream_flags();
    }

    if (sound_playback_state.flags00 & SOUND_STREAM_PLAYING) {
        if (sound_playback_state.flags00 & SOUND_STREAM_PAUSED) {
            SoundTask *task = &sound_stream_task;

            update_audio_ramp(task);
            if (task->ramp_mode == SOUND_FADE_DONE) {
                audio_handle_stream_control_event(AUDIO_STOP_CD);
            }
        } else {
            check_cd_stream_end();
        }
    }
}
