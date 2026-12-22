#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/monster/mandara.h"


/* Fade the primitive as the effect countdown expires, then set completion flags. */
void fade_out_timed_effect(MandaraWavyStripBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    s16 ticks_left;

    ticks_left = effect->ticks_remaining;
    if (ticks_left < 16) {
        s8 shade = ticks_left * 3;

        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
    } else {
        sprite->color.word = 0x808080;
    }
    effect->ticks_remaining--;
    if ((s16)effect->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
