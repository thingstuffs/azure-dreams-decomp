#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame.h"
#include "shared/object_node.h"

#include "town/minigame/keima.h"

/* Advances a timed color fade and sets completion flags at the final threshold. */
void update_timed_color_fade(KeimaFadeState *effect, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    s32 phase;
    s16 frames_left;
    u16 phase_value;

    phase = effect->phase;
    phase_value = effect->phase;
    frames_left = effect->delay - 1;
    effect->delay = frames_left;
    switch (phase) {
    case KEIMA_TIMED_BRIGHTEN:
        effect->color += 0x40404;
        if ((s16)effect->delay < 0) {
            effect->delay = 270;
            effect->phase++;
        }
        break;
    case KEIMA_TIMED_HOLD:
        if (frames_left < 0) {
            effect->phase = phase_value + 1;
        }
        break;
    case KEIMA_TIMED_DIM:
        effect->color += 0xFFF7F7F8;
        if (effect->color <= 0x80808) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
}
