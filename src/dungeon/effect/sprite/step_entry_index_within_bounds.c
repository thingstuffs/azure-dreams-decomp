#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite/linked_object_chain.h"

/* Refresh the entry value and handle index stepping and bounds. */
void step_entry_index_within_bounds(SpriteFrameState *entry, s16 *step, s32 lower, s32 upper)
{
    s32 pending_update;
    LinkedSpriteSource *source;
    s8 index;

    source = entry->source;
    entry->frame_entry = &source->frames[entry->frame_index];
    if (*step > 0) {
        entry->frame_index++;
    } else if (*step < 0) {
        entry->frame_index--;
    }

    index = entry->frame_index;
    if (index < (s16)lower) {
        pending_update = entry->flags | SPRITE_ANIM_ENDED;
        entry->frame_index = lower;
        entry->flags = pending_update;
        return;
    }
    if (index > (s16)upper) {
        pending_update = entry->flags | SPRITE_ANIM_ENDED;
        entry->frame_index = upper;
        entry->flags = pending_update;
        return;
    }
    entry->flags &= ~SPRITE_ANIM_ENDED;
}
