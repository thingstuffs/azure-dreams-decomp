#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus.h"

/* Resets the CD mix and the stream fade task and clears the current, pending and paused stream fields. */
void reset_cd_stream_positions_and_mix(void) {
    set_cd_ext_reverb_or_mix(AUDIO_INPUT_CD, 0, 0);
    initialize_audio_ramp_defaults(&sound_stream_task);

    sound_playback_state.stream_start_sector = 0;
    sound_playback_state.stream_end_sector = 0;
    sound_playback_state.stream_xa_channel = 0;
    sound_playback_state.stream_xa_file = 0;
    sound_playback_state.pending_start_sector = 0;
    sound_playback_state.pending_end_sector = 0;
    sound_playback_state.pending_xa_channel = 0;
    sound_playback_state.pending_xa_file = 0;
    sound_playback_state.paused_sector = 0;
}
