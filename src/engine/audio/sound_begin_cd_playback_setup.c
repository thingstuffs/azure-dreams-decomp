#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"
#include "slus.h"

/* Enters mode 2, activates pending status fields, resets subsystems, and registers status callbacks. */
void sound_begin_cd_playback_setup(void) {
    SoundPlaybackState *status;
    u8 pending_2c;
    u8 pending_2d;

    audio_sequence_task_mode.ramp_mode = 2;

    status = &sound_playback_state;
    pending_2c = status->stream_xa_file;
    pending_2d = status->stream_xa_channel;

    status->cd_filter_file = pending_2c;
    status->cd_filter_channel = pending_2d;
    status->flags04 |= 0x200;

    set_cd_ext_reverb_or_mix(0, 0, 0);
    set_spu_cd_or_ext_volume(0, 0, 0);
    Control_CD(0xE, 0, &status->cd_mode);
    Control_CD(0xD, (void *)(s32) status->stream_start_sector, &status->cd_filter_file);
}
