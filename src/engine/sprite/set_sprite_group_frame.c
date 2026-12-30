#include "common.h"
#include "engine/texture.h"
#include "shared/animation_views.h"

/* Sets the sprite's frame to an entry of one of its animation tables, records the index and clears
 * SPRITE_UPDATED_THIS_FRAME. */
void set_sprite_group_frame(SpriteFrameState *sprite, s16 table_index, s16 entry_index) {
    SpriteFrameState *sprite_alias = sprite;
    SpriteFrameGroup *entry_tables = (*sprite_alias->animation_resource)->parts.list.groups;
    AnimationFrameEntry *entry = entry_tables[table_index].entries + entry_index;

    sprite_alias->frame_entry = entry;
    sprite_alias->source = entry->source.commands;
    sprite_alias->frame_index = entry_index;
    sprite_alias->flags &= ~SPRITE_UPDATED_THIS_FRAME;
}
