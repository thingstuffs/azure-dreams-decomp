#include "shared/sound_state.h"
#include "common.h"
#include "shared/sound_volume.h"
#include "engine/audio.h"
#include "engine/audio/data.h"
#include "slus.h"
#include "engine/audio/sequence.h"
#include "sdk/libcd.h"

/* Set a sound task's ramp level and mode to their defaults, clear its fade mode and set both fade steps to 10. */
void init_audio_ramp_defaults(SoundTask *task) {
    task->ramp_level = 0x80;
    task->ramp_mode = SOUND_FADE_DONE;
    task->fade_mode = SOUND_FADE_NONE;
    task->fade_in_step = 0xA;
    task->fade_out_step = 0xA;
}

/* Clears the playback status, sets the volume scales to full and gives the sequence and the CD stream task
 * their defaults, volume callback, levels and steps. */
void reset_audio_status(void) {
    sound_playback_state.playback_flags = 0;
    sound_playback_state.pending_flags = 0;
    sound_playback_state.playback_flags = SOUND_STEREO;
    sound_playback_state.unk_1E = 0x5A;
    sound_playback_state.pending_selection = SOUND_SELECTION_NONE;

    sound_playback_state.stream_start_sector = 0;
    sound_playback_state.stream_end_sector = 0;
    sound_playback_state.stream_xa_channel = 0;
    sound_playback_state.stream_xa_file = 0;
    sound_playback_state.pending_start_sector = 0;
    sound_playback_state.pending_end_sector = 0;
    sound_playback_state.pending_xa_channel = 0;
    sound_playback_state.pending_xa_file = 0;
    sound_playback_state.paused_sector = 0;
    sound_playback_state.sequence_slot = 0;
    sound_playback_state.bank_index = 0;

    g_volume_scale.effects = VOLUME_SCALE_UNITY;
    g_volume_scale.sequence = VOLUME_SCALE_UNITY;
    g_volume_scale.stream = VOLUME_SCALE_UNITY;

    audio_queue_drain_count[0] = 0;
    init_audio_ramp_defaults(&sound_sequence_task);

    init_audio_ramp_defaults(&sound_stream_task);

    sound_sequence_task.callback = apply_scaled_sound_slot_volume;
    sound_sequence_task.fade_level = SEQUENCE_DEFAULT_VOLUME;
    sound_sequence_task.fade_target = SEQUENCE_DEFAULT_VOLUME;
    sound_sequence_task.ramp_target = 0x50;
    sound_sequence_task.ramp_step = 2;

    sound_stream_task.callback = apply_scaled_cd_stream_volume;
    sound_stream_task.fade_level = AUDIO_LEVEL_MAX;
    sound_stream_task.fade_target = AUDIO_LEVEL_MAX;
    sound_stream_task.ramp_step = 0x14;
    sound_stream_task.ramp_target = 0;

    sound_playback_state.cd_mode = CD_MODE_XA_FILTERED_DOUBLE;
}
