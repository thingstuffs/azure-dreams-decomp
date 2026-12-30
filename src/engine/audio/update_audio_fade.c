#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"

/* Steps a sound task's fade up or down and calls its callback; when a fade-out reaches 0 it returns -1 without
 * calling it, otherwise it returns 0. */
s32 update_audio_fade(SoundTask *task) {
    s16 next_value;

    switch (task->fade_mode) {
    case SOUND_FADE_UP:
        next_value = task->fade_level + task->fade_in_step;
        task->fade_level = next_value;
        if (task->fade_target < next_value) {
            task->fade_level = task->fade_target;
            task->fade_mode = SOUND_FADE_DONE;
        }
        break;
    case SOUND_FADE_DOWN:
        next_value = task->fade_level - task->fade_out_step;
        task->fade_level = next_value;
        if (next_value <= 0) {
            task->fade_level = 0;
            return -1;
        }
        break;
    default:
        return 0;
    }

    if (task->callback != NULL) {
        task->callback();
    }
    return 0;
}
