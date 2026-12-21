#include "shared/object_node.h"
#include "shared/game_state.h"
#include "common.h"
#include "engine/node.h"
#include "engine/node/scene_slot.h"
#include "engine/scene.h"
#include "slus.h"

/* Freelist/active-list node. next at 0x00, prev at 0x04, a slot pointer at
 * 0x08, another slot pointer at 0x0C, flags at 0x1E. Total size 0x124
 * bytes (zeroed via zero_words(node, 0x49) on allocation). */


extern ObjectNodeHeader *free_node_list_head;   /* freelist head */
extern ObjectNodeHeader *active_node_list_head;   /* active list head */

/* Allocates and initializes an active node, reclaiming an eligible active node if needed and allowed. */
ObjectNodeHeader *allocate_flagged_object_node(s32 flags)
{
    ObjectNodeHeader *node;
    ObjectNodeHeader *free_head;
    ObjectNodeHeader *active_head;
    SceneNodeSlot *slot;
    u8 *payload_end;
    void *buffer;
    ObjectNodeHeader **freelist_ptr;
    ObjectNodeHeader **active_ptr;
    ObjectNodeHeader **active_ptr_early;

    freelist_ptr = &free_node_list_head;
    active_ptr_early = &active_node_list_head;
    if ((GAME_STATE->log.head.flags & 0x2) && (flags & 0x200)) {
        return 0;
    }

    free_head = *freelist_ptr;
    if (free_head != 0) {
        node = free_head;
        free_node_list_head = node->next;
        zero_words(node, 0x49);

        active_ptr = active_ptr_early;
        active_head = *active_ptr;
        active_node_list_head = node;
        node->next = active_head;
        if (active_head != 0) {
            active_head->pprev = &node->next;
        }

        node->flags = flags | 0x4000;

        slot = (SceneNodeSlot *)node;
        payload_end = slot->payload + sizeof(slot->payload);
        buffer = payload_end;
        if (flags & 0x100) {
            buffer = payload_end - 0x30;
            node->sprite = buffer;
        } else if (flags & 0x6) {
            buffer = payload_end - 0x24;
            node->sprite = buffer;
        } else if (flags & 0x41) {
            buffer = payload_end - 0x18;
            node->sprite = buffer;
        }

        if (flags & 0x157) {
            u8 *position_end = buffer;
            buffer = position_end - 0x18;
            node->position = buffer;
        }

        return node;
    }

    if (flags & 0x200) {
        return 0;
    }
    return evict_node_and_allocate(flags, 0);
}
