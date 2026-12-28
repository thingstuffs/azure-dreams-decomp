#include "common.h"
#include "engine/texture.h"
#include "shared/animation_views.h"

/* Sets the sprite's frame to an entry of one of its animation tables, records the index and clears
 * SPRITE_UPDATED_THIS_FRAME. */
void set_sprite_group_frame(SpriteFrameState *state_data, s16 table_index, s16 entry_index)
{
    SpriteFrameState *state = state_data;
    SpriteFrameGroup *entry_tables = (*state->animation_resource)->parts.list.groups;
    AnimationFrameEntry *entry = entry_tables[table_index].entries + entry_index;

    state->frame_entry = entry;
    state->source = entry->source.commands;
    state->frame_index = entry_index;
    state->flags &= ~SPRITE_UPDATED_THIS_FRAME;
}
