#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame.h"
#include "shared/object_node.h"

#include "town/minigame/keima.h"

/* Advances a timed color fade and sets completion flags at the final threshold. */
void advance_timed_color_fade(KeimaFadeState *effect) {
    s32 phase;
    s32 frames_left;
    u16 phase_value;
    s32 color;

    phase = effect->phase;
    phase_value = effect->phase;
    frames_left = effect->delay - 1;
    effect->delay = frames_left;
    switch (phase) {
    case 0:
        effect->color += 0x40404;
        if (((s16)effect->delay) < 0) {
            effect->delay = 0x10E;
            effect->phase++;
        }
        break;
    case 1:
        if ((s16)frames_left < 0) {
            effect->phase = phase_value + 1;
        }
        break;
    case 2:
        color = effect->color + 0xFFF7F7F8;
        effect->color = color;
        if (color <= 0x80808) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}
