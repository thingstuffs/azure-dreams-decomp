#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"

/*
 * Walks type-two table slots and their 12-byte nodes through flag 0x80, replacing the value only
 * for nodes with flag 0x20 and the requested ID.
 */
void set_animation_child_source(SpriteFrameState *sprite, void *source, s32 entry_id) {
    SpriteBundle **resource = sprite->animation_resource;
    AnimationFrameEntry *entry = (AnimationFrameEntry *)&(*resource)->parts.list[(*resource)->parts.index];
    SpritePartCommand *part;

    for (; entry < (*resource)->parts.listEnd; entry++) {
        if (entry->kind == 2) {
            part = entry->source;
            do {
                if ((part->flags & 0x20) && (s16)part->clut == entry_id) {
                    part->data.callback = source;
                }
            } while (!((part++)->flags & 0x80));
        }
        resource = sprite->animation_resource;
    }
}
