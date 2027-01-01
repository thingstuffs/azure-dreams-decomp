#include "common.h"
#include "engine/texture.h"

/* Marks (flag bit 0) every slot that holds a resource. */
void mark_sprite_resources_for_purge(void) {
    s32 entry_index;

    for (entry_index = 0; entry_index < 6; entry_index++) {
        SpriteResourceSlot *entry = &sprite_resource_slots[entry_index];
        if (entry->resource) {
            entry->flags |= SPRITE_RESOURCE_PURGE;
        }
    }
}
