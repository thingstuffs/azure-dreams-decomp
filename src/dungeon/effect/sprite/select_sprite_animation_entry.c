#include "common.h"
#include "dungeon/effect/sprite/linked_object_chain.h"

typedef struct {
    LinkedSpriteFrame *frame_entry;
    s8 frame_index;
    s8 frame_ticks;
    s8 pad6[2];
    LinkedSpriteSource *source;
    s8 padC[8];
    u16 flags;
} Object;

/* Select a linked transform frame and reset the animation state. */
void select_sprite_animation_entry(Object *sprite_state, s16 entry_index) {
    LinkedSpriteFrame *frames;
    sprite_state->frame_index = entry_index;
    sprite_state->frame_ticks = 0;
    frames = sprite_state->source->frames;
    sprite_state->flags &= 0x9FFF;
    sprite_state->frame_entry = &frames[entry_index];
}
