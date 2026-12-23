#include "common.h"
#include "engine/texture.h"
#include "shared/animation_views.h"

/* Selects and caches a table entry and its value, records its index, and clears flag 0x40. */
void select_indirect_table_entry(SpriteFrameState *state_data, s16 table_index, s16 entry_index)
{
    SpriteFrameState *state = state_data;
    AnimationFrameEntry **entry_tables = (*state->animation_resource)->parts.list;
    AnimationFrameEntry *entry = entry_tables[table_index] + entry_index;

    state->frame_entry = entry;
    state->source = entry->source;
    state->frame_index = entry_index;
    state->flags &= ~SPRITE_UPDATED_THIS_FRAME;
}
