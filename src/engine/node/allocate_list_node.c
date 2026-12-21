#include "shared/object_node.h"
#include "shared/game_state.h"
#include "common.h"
#include "shared/sys_flags.h"

#include "engine/node.h"
#include "engine/node/scene_slot.h"
#include "slus.h"

/* Allocates and initializes a node with the requested flags and links it at the list head. */
ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head)
{
    ObjectNodeHeader *node;
    ObjectNodeHeader *free_node;
    SceneNodeSlot *slot;
    u8 *payload_end;
    void *payload_cursor;

    if ((GAME_STATE->log.head.flags & 0x2) && (flags & 0x200)) {
        return 0;
    }

    {
        extern ObjectNodeHeader *free_node_list_head;
        free_node = free_node_list_head;
    }
    if (free_node != 0) {
        node = free_node;
        {
            extern ObjectNodeHeader *free_node_list_head;
            free_node_list_head = node->next;
        }
        zero_words(node, 0x49);

        node->next = *list_head;
        *list_head = node;
        node->pprev = list_head;
        if (node->next != 0) {
            node->next->pprev = &node->next;
        }

        node->flags = (u16)(flags | NODE_ACTIVE);

        slot = (SceneNodeSlot *)node;
        payload_end = slot->payload + sizeof(slot->payload);
        payload_cursor = payload_end;
        if (flags & 0x100) {
            payload_cursor = payload_end - 0x30;
            node->sprite = payload_cursor;
        } else if (flags & 0x6) {
            payload_cursor = payload_end - 0x24;
            node->sprite = payload_cursor;
        } else if (flags & 0x41) {
            payload_cursor = payload_end - 0x18;
            node->sprite = payload_cursor;
        }

        if (flags & 0x157) {
            u8 *position_end = payload_cursor;
            payload_cursor = position_end - 0x18;
            node->position = payload_cursor;
        }

        return node;
    }

    if (flags & 0x200) {
        return 0;
    }
    return evict_node_and_allocate(flags, list_head);
}
