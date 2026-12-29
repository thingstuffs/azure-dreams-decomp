#include "shared/sound_state.h"
#include "shared/sound_volume.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/audio/sequence.h"

/* Steps the ramp of a sound task up to 0x7F or down to ramp_target, then calls the callback that applies the volume. */
void update_audio_ramp(SoundTask *ramp) {
    s16 next_value;
    s16 target;
    sound_task_callback_fn callback;

    switch (ramp->ramp_mode) {
    case SOUND_FADE_UP:
        next_value = ramp->ramp_level + ramp->ramp_step;
        ramp->ramp_level = next_value;
        if (next_value >= 0x80) {
            ramp->ramp_level = AUDIO_LEVEL_MAX;
            ramp->ramp_mode = SOUND_FADE_DONE;
        }
        break;
    case SOUND_FADE_DOWN:
        next_value = ramp->ramp_level - ramp->ramp_step;
        target = ramp->ramp_target;
        ramp->ramp_level = next_value;
        if (next_value < ramp->ramp_target) {
            ramp->ramp_level = target;
            ramp->ramp_mode = SOUND_FADE_DONE;
        }
        break;
    default:
        return;
    }

    callback = ramp->callback;
    if (callback != NULL) {
        callback();
    }
}
