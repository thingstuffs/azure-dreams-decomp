#include "common.h"
#include "engine/texture.h"
#include "engine/texture/frame_selection.h"

/* Selects and caches a table entry and its value, records its index, and clears flag 0x40. */
void select_indirect_table_entry(void *state_data, s16 table_index, s16 entry_index)
{
    SpriteFrameSelection *state = state_data;
    AnimationFrameEntry **entry_tables = (*state->resource)->parts.list;
    AnimationFrameEntry *entry = entry_tables[table_index] + entry_index;

    state->frame_entry = entry;
    state->source = entry->source;
    state->frame_index = (s8)entry_index;
    state->flags &= 0xFFBF;
}
