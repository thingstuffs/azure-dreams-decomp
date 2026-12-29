#include "common.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite/linked_object_chain.h"

/* Select a linked transform frame and reset the animation state. */
void select_sprite_animation_entry(SpriteFrameState *sprite_state, s16 entry_index) {
    LinkedSpriteSource *source;
    LinkedSpriteFrame *frames;

    sprite_state->frame_index = entry_index;
    sprite_state->frame_ticks = 0;
    source = sprite_state->source;
    frames = source->frames;
    sprite_state->flags &= ~SPRITE_ANIM_DONE;
    sprite_state->frame_entry = &frames[entry_index];
}
