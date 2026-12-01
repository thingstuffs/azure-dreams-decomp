#include "common.h"
#include "engine/texture.h"

/* Set status bit 0 for the entry matching the lookup key, if found. */
void mark_sprite_resource_for_purge(s16 lookup_key) {
    s32 entry_index = find_sprite_resource_slot_by_id(lookup_key);

    if (entry_index != -1) {
        sprite_resource_slots[entry_index].flags = sprite_resource_slots[entry_index].flags | 1;
    }
}
