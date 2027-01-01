#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "shared/audio_commands.h"

/* Services the CD stream: stops the CD when a pausing stream has faded out, else watches for the stream's end. */
void update_cd_stream_ramp_and_completion(void) {
    if (sound_playback_state.pending_flags & SOUND_STREAM_STARTING) {
        start_cd_stream_and_mix_when_ready();
    }

    if (sound_playback_state.playback_flags & SOUND_STREAM_PLAYING) {
        if (sound_playback_state.playback_flags & SOUND_STREAM_PAUSED) {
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
