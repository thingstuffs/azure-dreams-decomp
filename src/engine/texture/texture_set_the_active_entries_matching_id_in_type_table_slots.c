#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"

/*
 * Walks type-two table slots and their 12-byte nodes through flag 0x80, replacing the value only
 * for nodes with flag 0x20 and the requested ID.
 */
void set_animation_child_source(SpriteFrameState *sprite, SpritePartCallback callback, s32 entry_id) {
    SpriteBundle **resource = sprite->animation_resource;
    AnimationFrameEntry *entry = (AnimationFrameEntry *)&(*resource)->parts.list.groups[(*resource)->parts.index];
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
