#include "shared/sound_state.h"
#include "common.h"
#include "shared/sound_volume.h"
#include "engine/audio.h"
#include "slus.h"

/* Canonical "task/timer object" struct shared with func_80055990's own SoundTask
   (src/code.c) and w_800540A8.c's SoundTask / w_80054C58.c's SoundTask: field0 is
   revealed here as a function pointer (this function stores a callback address into it),
   and the two 4-byte pad windows are each a pair of s16 fields. */

/* Same layout as SoundTask (SoundTask family), independently named per its own
   global address per convention. */

/* Extends the SoundPlaybackState view already established in w_800540A8.c / w_80054C58.c /
   w_8005405C.c (flags1@0x0, flags2@0x4, field8/fieldC/field10/field14@0x8/0xC/0x10/0x14,
   field30..33@0x30..0x33) with the additional fields this function touches in the
   0x18-0x29 window. */

extern s32 audio_stream_request_count[];

/* Resets global status and initializes two task objects with callbacks and defaults. */
void reset_audio_status(void) {
    sound_playback_state.flags00 = 0;
    sound_playback_state.flags04 = 0;
    sound_playback_state.flags00 = 0x10;
    sound_playback_state.unk_1E = 0x5A;
    sound_playback_state.pending_selection = -1;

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

    g_volume_scale[0] = 0x7FFF;
    g_volume_scale[1] = 0x7FFF;
    g_volume_scale[2] = 0x7FFF;

    audio_stream_request_count[0] = 0;
    initialize_audio_ramp_defaults(&sound_sequence_task);

    initialize_audio_ramp_defaults(&sound_stream_task);

    sound_sequence_task.callback = apply_scaled_sound_slot_volume;
    sound_sequence_task.fade_level = 0x64;
    sound_sequence_task.fade_target = 0x64;
    sound_sequence_task.ramp_target = 0x50;
    sound_sequence_task.ramp_step = 2;

    sound_stream_task.callback = apply_scaled_cd_stream_volume;
    sound_stream_task.fade_level = 0x7F;
    sound_stream_task.fade_target = 0x7F;
    sound_stream_task.ramp_step = 0x14;
    sound_stream_task.ramp_target = 0;

    sound_playback_state.cd_mode = 0xC8;
}
