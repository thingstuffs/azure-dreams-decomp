#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"

typedef struct AnimationChildEntry {
    u8 flags;
    u8 pad01[5];
    s16 id;
    void *source;
} AnimationChildEntry;

/*
 * Walks type-two table slots and their 12-byte nodes through flag 0x80, replacing the value only
 * for nodes with flag 0x20 and the requested ID.
 */
void set_animation_child_source(SpriteFrameState *sprite, void *source, s32 entry_id) {
    SpriteBundle **resource = sprite->animation_resource;
    SpriteBundle *bundle = *resource;
    SpritePartListEntry *slot = (SpritePartListEntry *)(bundle->parts.list + bundle->parts.index);
    AnimationChildEntry *entry;
    AnimationChildEntry *current;

    if (slot < bundle->parts.listEnd) {
        do {
            if (slot->kind == 2) {
                entry = (AnimationChildEntry *)slot->parts;
                current = entry;
                do {
                    if ((entry->flags & 0x20) && current->id == entry_id) {
                        current->source = source;
                    }
                    current++;
                } while (!((entry++)->flags & 0x80));
            }
            /* Fetch the bound through the current resource after updating the slot. */
            resource = sprite->animation_resource;
            slot++;
        } while (slot < (*resource)->parts.listEnd);
    }
}
