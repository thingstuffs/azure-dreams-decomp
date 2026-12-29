#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "engine/cd_commands.h"

/* Begins CD stream playback: fades the sequence down, mutes the CD input, marks the stream starting and queues the CD
 * mode and filter. */
void sound_begin_cd_playback_setup(void) {
    SoundPlaybackState *status;
    u8 xa_file;
    u8 xa_channel;

    audio_sequence_task_mode.ramp_mode = SOUND_FADE_DOWN;

    status = &sound_playback_state;
    xa_file = status->stream_xa_file;
    xa_channel = status->stream_xa_channel;

    status->cd_filter_file = xa_file;
    status->cd_filter_channel = xa_channel;
    status->flags04 |= SOUND_STREAM_STARTING;

    set_cd_ext_reverb_or_mix(0, 0, 0);
    set_spu_cd_or_ext_volume(0, 0, 0);
    Control_CD(CdlSetmode, 0, &status->cd_mode);
    Control_CD(CdlSetfilter, (void *)status->stream_start_sector, &status->cd_filter_file);
}
