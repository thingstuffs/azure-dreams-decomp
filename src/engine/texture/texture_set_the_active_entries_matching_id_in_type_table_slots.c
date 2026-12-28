#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"

/*
 * Sets the callback of every callback sprite part with the given ID (kept in its clut) in the sprite's type-2 part
 * lists.
 */
void set_animation_part_draw_callback_by_id(SpriteFrameState *sprite, SpritePartCallback callback, s32 entry_id) {
    SpriteBundle **resource = sprite->animation_resource;
    AnimationFrameEntry *entry = (AnimationFrameEntry *)&(*resource)->parts.list.groups[(*resource)->parts.group_count];
    SpritePartCommand *part;

    for (; entry < (*resource)->parts.listEnd.entry; entry++) {
        if (entry->kind == 2) {
            part = entry->source.commands;
            do {
                if ((part->flags & SPRITE_PART_CALLBACK) && (s16)part->clut == entry_id) {
                    part->data.callback = callback;
                }
            } while (!((part++)->flags & SPRITE_PART_LAST));
        }
        resource = sprite->animation_resource;
    }
}
