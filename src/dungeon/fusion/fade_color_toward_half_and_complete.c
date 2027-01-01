#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/actor.h"
#include "dungeon/actor/positioned_graphic_effect.h"

/* Waits for its countdown, then fades the sprite to the neutral colour level and marks the effect for removal. */
void fade_color_toward_half_and_complete(PositionedGraphicEffectBody *effect, s32 unused, SpriteFrameState *sprite) {
    s32 intensity;

    switch (effect->phase) {
    default:
        return;

    case FUSION_GLOW_WAIT:
        effect->frames_left--;
        if (effect->frames_left <= 0) {
            effect->frames_left = 16;
            effect->phase++;
        }
        break;

    case FUSION_GLOW_TO_NEUTRAL:
        intensity = sprite->color.c.r;
        intensity += (COLOR_NEUTRAL_LEVEL - intensity) / effect->frames_left;
        sprite->color.c.r = intensity;
        sprite->color.c.b = intensity;
        sprite->color.c.g = intensity;
        effect->frames_left--;
        if (effect->frames_left <= 0) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
}
