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
void select_sprite_animation_entry(Object *object, s16 entry_index) {
    LinkedSpriteFrame *frames;
    object->frame_index = (s8)entry_index;
    object->frame_ticks = 0;
    frames = object->source->frames;
    object->flags &= 0x9FFF;
    object->frame_entry = &frames[entry_index];
}
