#include "shared/object_node.h"
#include "shared/game_state.h"
#include "common.h"
#include "shared/sys_flags.h"

#include "engine/node.h"
#include "engine/node/scene_slot.h"
#include "slus.h"
#include "shared/action_log_codes.h"

/* Allocates and initializes a node with the requested flags and links it at the list head. */
ObjectNodeHeader *alloc_list_node(s32 flags, ObjectNodeHeader **list_head) {
    ObjectNodeHeader *node;
    ObjectNodeHeader *free_node;
    u8 *payload_end;
    void *payload_cursor;

    if ((GAME_STATE->log.head.flags & LOG_RESTORE) && (flags & NODE_EVICTABLE)) {
        return NULL;
    }

    free_node = free_node_list_head;
    if (free_node != NULL) {
        node = free_node;
        free_node_list_head = node->next;
        zero_words(node, SCENE_NODE_WORDS);

        node->next = *list_head;
        *list_head = node;
        node->pprev = list_head;
        if (node->next != NULL) {
            node->next->pprev = &node->next;
        }

        node->flags = flags | NODE_ACTIVE;

        payload_end = NODE_BODY(node) + SCENE_NODE_BODY_SIZE;
        payload_cursor = payload_end;
        if (flags & NODE_ANIMATION) {
            payload_cursor = payload_end - NODE_ANIMATION_BYTES;
            node->sprite = payload_cursor;
        } else if (flags & NODE_SPRITE_MASK) {
            payload_cursor = payload_end - NODE_SPRITE_BYTES;
            node->sprite = payload_cursor;
        } else if (flags & NODE_PLAIN_SPRITE_MASK) {
            payload_cursor = payload_end - NODE_PLAIN_SPRITE_BYTES;
            node->sprite = payload_cursor;
        }

        if (flags & NODE_POSITION_MASK) {
            u8 *position_end = payload_cursor;
            payload_cursor = position_end - NODE_POSITION_BYTES;
            node->position = payload_cursor;
        }

        return node;
    }

    if (flags & NODE_EVICTABLE) {
        return NULL;
    }
    return evict_node_and_allocate(flags, list_head);
}
