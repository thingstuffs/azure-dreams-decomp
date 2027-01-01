#include "shared/sound_state.h"
#include "common.h"

#include "engine/audio.h"
#include "slus.h"
#include "engine/scene/cd_cohort_types.h"

/* Acts when bit 2 of the CD flags is set. With a stream pending it stops the CD, which starts that stream unless
 * paused; else it marks the stream playing and sets its volume and CD mix, unless paused.
 */
void start_cd_stream_and_mix_when_ready(void) {
    if (get_cd_status_with_stream_start_bit() & CD_DRIVER_STREAM_READY) {
        sound_playback_state.pending_flags &= ~SOUND_STREAM_STARTING;
        if (sound_playback_state.pending_start_sector != 0) {
            audio_handle_stream_control_event(AUDIO_STOP_CD);
            return;
        }
        if (!(sound_playback_state.playback_flags & SOUND_STREAM_PAUSED)) {
            sound_playback_state.playback_flags |= SOUND_STREAM_PLAYING;
            apply_scaled_cd_stream_volume();
            set_cd_ext_reverb_or_mix(AUDIO_INPUT_CD, 0, 1);
        }
    }
}
