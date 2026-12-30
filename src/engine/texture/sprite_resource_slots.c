/* The slots that hold loaded sprite resources: find, bind, clear. */
#include "common.h"
#include "shared/object_node.h"
#include "slus.h"
#include "engine/texture.h"
#include "sdk/libc.h"
#include "engine/texture/sprite_resource_buffers_data.h"

/* Clear all six resident sprite resource slots. */
void clear_sprite_work_table(void) {
    bzero(sprite_resource_slots, sizeof sprite_resource_slots);
}

/* Return the indexed 0xD000-byte global block. */
void *get_sprite_resource_slot_buffer(s32 index) {
    return &sprite_resource_slot_buffers[index];
}

/*
 * Returns the first of six sprite_resource_slots whose resource is null, or -1 when all are
 * occupied.
 */
s32 find_free_sprite_resource_slot(void) {
    s32 free_index = -1;
    s32 slot_index = 0;

    for (; slot_index < 6; slot_index++) {
        if (sprite_resource_slots[slot_index].resource == NULL) {
            free_index = slot_index;
            break;
        }
    }
    return free_index;
}

/* Searches six sprite_resource_slots for the requested ID and returns its index, or -1 when absent. */
s32 find_sprite_resource_slot_by_id(s32 resource_id) {
    s32 match_index = -1;
    s32 slot_index = 0;

    for (; slot_index < 6; slot_index++) {
        if (sprite_resource_slots[slot_index].id == resource_id) {
            match_index = slot_index;
            break;
        }
    }
    return match_index;
}

/* Compute a block index from a raw address using signed division by 0xD000. */
s32 get_resource_block_index_from_address(struct SpriteBundle *address) {
    return ((u8 *)address - sprite_resource_slot_buffers[0]) / 0xD000;
}

/*
 * Resolves the sprite resource ID, stores the matching slot address in the sprite of the node, and
 * returns the node.
 */
ObjectNodeHeader *bind_sprite_resource_slot_record(ObjectNodeHeader *node, short entry_id) {
    node->sprite->animation_resource = &sprite_resource_slots[find_sprite_resource_slot_by_id(entry_id)].resource;
    return node;
}
