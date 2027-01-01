#include "common.h"
#include "engine/texture.h"

/* Clear flag bit 0 in the slot matching resource_id and return 1 if found, else 0. */
s32 retain_sprite_resource_in_cache(s16 resource_id) {
    s32 slot_index = find_sprite_resource_slot_by_id(resource_id);

    if (slot_index != -1) {
        sprite_resource_slots[slot_index].flags &= ~SPRITE_RESOURCE_PURGE;
        return 1;
    }
    return 0;
}
