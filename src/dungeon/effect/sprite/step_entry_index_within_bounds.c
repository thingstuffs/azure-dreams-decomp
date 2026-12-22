#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite/linked_object_chain.h"

/* Refresh the entry value and handle index stepping and bounds. */
void step_entry_index_within_bounds(SpriteFrameState *sprite, s16 *step, s32 lower, s32 upper)
{
    LinkedSpriteSource *source;
    s8 index;

    source = sprite->source;
    sprite->frame_entry = &source->frames[sprite->frame_index];
    if (*step > 0) {
        sprite->frame_index++;
    } else if (*step < 0) {
        sprite->frame_index--;
    }

    index = sprite->frame_index;
    if (index < (s16)lower) {
        sprite->frame_index = lower;
        sprite->flags |=
            SPRITE_ANIM_ENDED;
        return;
    }
    if (index > (s16)upper) {
        sprite->frame_index = upper;
        sprite->flags |=
            SPRITE_ANIM_ENDED;
        return;
    }
    sprite->flags &= ~SPRITE_ANIM_ENDED;
}
