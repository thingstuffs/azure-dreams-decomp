#include "shared/sound_state.h"
#include "common.h"

#include "engine/audio.h"
#include "slus.h"

/*
 * Acts when bit 2 of the CD status is set, which also stands for a retry that is due. A stream that waits is started;
 * otherwise the stream is marked as playing unless it is paused, and gets its volume and the CD input.
 */
void start_cd_stream_and_mix_when_ready(void) {
    if (get_cd_status_with_stream_start_bit() & 4) {
        sound_playback_state.flags04 &= ~SOUND_STREAM_STARTING;
        if (sound_playback_state.pending_start_sector != 0) {
            audio_handle_stream_control_event(AUDIO_STOP_CD);
            return;
        }
        if (!(sound_playback_state.flags00 & SOUND_STREAM_PAUSED)) {
            sound_playback_state.flags00 |= SOUND_STREAM_PLAYING;
            apply_scaled_cd_stream_volume();
            set_cd_ext_reverb_or_mix(0, 0, 1);
        }
    }
}
