#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio.h"

/* Raises or lowers the active gauge, calling its callback after an update or returning -1 on depletion. */
s32 update_audio_fade(SoundTask *gauge)
{
    s16 next_value;

    switch (gauge->fade_mode) {
    case SOUND_FADE_UP:
        next_value = gauge->fade_level + gauge->fade_in_step;
        gauge->fade_level = next_value;
        if (gauge->fade_target < next_value) {
            gauge->fade_level = gauge->fade_target;
            gauge->fade_mode = SOUND_FADE_DONE;
        }
        break;
    case SOUND_FADE_DOWN:
        next_value = gauge->fade_level - gauge->fade_out_step;
        gauge->fade_level = next_value;
        if (next_value <= 0) {
            gauge->fade_level = 0;
            return -1;
        }
        break;
    default:
        return 0;
    }

    if (gauge->callback != 0) {
        gauge->callback();
    }
    return 0;
}
