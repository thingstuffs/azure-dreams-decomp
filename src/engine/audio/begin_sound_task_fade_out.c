#include "engine/audio/begin_sound_task_fade_out.h"

#include "common.h"

#include "engine/audio.h"
#include "shared/audio_commands.h"

/* Starts a fade down of the sound task, with a step chosen by the low byte of the event. */
void begin_sound_task_fade_out(s32 fade_command, SoundTask *task) {
    s32 fade_out_step;

    if (task->fade_mode != SOUND_FADE_DOWN) {
        task->fade_target = task->fade_level;
        task->fade_mode = SOUND_FADE_DOWN;
    }

    switch (fade_command & 0xFF) {
    case AUDIO_FADE_SEQUENCE_FAST:
    case AUDIO_FADE_CD_FAST:
        fade_out_step = 0xF;
        break;
    case AUDIO_FADE_SEQUENCE:
    case AUDIO_FADE_CD:
        fade_out_step = 4;
        break;
    case AUDIO_FADE_SEQUENCE_SLOW:
    case AUDIO_FADE_CD_SLOW:
        fade_out_step = 2;
        break;
    default:
        fade_out_step = 0xA;
        break;
    }
    task->fade_out_step = fade_out_step;
}
