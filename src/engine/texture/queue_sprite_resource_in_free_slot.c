#include "common.h"
#include "engine/texture.h"

/* Queues the reads of a sprite resource into a free slot and returns the slot index, or -1 if none is free. */
s32 queue_sprite_resource_in_free_slot(s32 resource_id) {
    s32 slot = find_free_sprite_resource_slot();

    if (slot != -1) {
        queue_sprite_resource_slot_reads(slot, resource_id);
    }
    return slot;
}
