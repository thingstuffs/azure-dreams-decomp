#include "slus/jtbl_80054F9C.h"

#include "common.h"

#include "engine/audio.h"

/* Starts a fade down of the sound task, with a step chosen by the low byte of the event. */
void begin_sound_task_fade_out(s32 pad_event, SoundTask *task) {
    s32 priority;

    if (task->fade_mode != SOUND_FADE_DOWN) {
        task->fade_target = task->fade_level;
        task->fade_mode = SOUND_FADE_DOWN;
    }

    switch (pad_event & 0xFF) {
    case 0xB1:
    case 0xB4:
        priority = 0xF;
        break;
    case 0xC1:
    case 0xC4:
        priority = 4;
        break;
    case 0xD1:
    case 0xD4:
        priority = 2;
        break;
    default:
        priority = 0xA;
        break;
    }
    task->fade_out_step = priority;
}
