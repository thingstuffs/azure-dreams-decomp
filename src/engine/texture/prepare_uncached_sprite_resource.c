#include "common.h"
#include "engine/texture.h"
#include "slus.h"

/* Allocate an unregistered entity's slot, retrying after cleanup if needed; return NULL if already registered. */
SpriteBundle *prepare_uncached_sprite_resource(s16 resource_id) {
    s32 slot_index;
    s32 no_slot = -1;

    slot_index = find_sprite_resource_slot_by_id(resource_id);
    if (slot_index == no_slot) {
        slot_index = queue_sprite_resource_in_free_slot(resource_id);
        if (slot_index == no_slot) {
            clear_marked_slot_entries();
            slot_index = queue_sprite_resource_in_free_slot(resource_id);
        }
        return get_sprite_resource_slot_buffer(slot_index);
    }
    return NULL;
}
