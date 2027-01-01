#include "shared/sound_state.h"
#include "common.h"
#include "shared/sound_volume.h"
#include "engine/audio.h"

/*
 * While SOUND_STREAM_PLAYING is set, makes the level of sound_stream_task, scaled by g_volume_scale.stream and its ramp
 * level, the CD input volume.
 */
void apply_scaled_cd_stream_volume(void) {
    s16 level;
    s32 scaled;

    if (sound_playback_state.playback_flags & SOUND_STREAM_PLAYING) {
        SoundTask *task = &sound_stream_task;

        level = (task->fade_level * g_volume_scale.stream) / VOLUME_SCALE_UNITY;
        scaled = level * task->ramp_level;
        level = scaled / 128;
        set_spu_cd_or_ext_volume(AUDIO_INPUT_CD, level, level);
    }
}
