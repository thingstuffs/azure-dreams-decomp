#include "shared/object_node.h"
#include "shared/game_state.h"
#include "common.h"
#include "engine/node.h"
#include "engine/node/scene_slot.h"
#include "engine/scene.h"
#include "slus.h"
#include "shared/action_log_codes.h"

/* Allocates and initializes an active node, reclaiming an eligible active node if needed and allowed. */
ObjectNodeHeader *alloc_flagged_object_node(s32 flags) {
    ObjectNodeHeader *node;
    ObjectNodeHeader *free_head;
    ObjectNodeHeader *active_head;
    u8 *payload_end;
    void *buffer;
    ObjectNodeHeader **freelist_ptr;
    ObjectNodeHeader **active_ptr_early;

    freelist_ptr = &free_node_list_head;
    active_ptr_early = &active_node_list_head;
    if ((GAME_STATE->log.head.flags & LOG_RESTORE) && (flags & NODE_EVICTABLE)) {
        return NULL;
    }

    free_head = *freelist_ptr;
    if (free_head != NULL) {
        node = free_head;
        free_node_list_head = node->next;
        zero_words(node, SCENE_NODE_WORDS);

        active_head = *active_ptr_early;
        active_node_list_head = node;
        node->next = active_head;
        if (active_head != NULL) {
            active_head->pprev = &node->next;
        }

        node->flags = flags | NODE_ACTIVE;

        payload_end = NODE_BODY(node) + SCENE_NODE_BODY_SIZE;
        buffer = payload_end;
        if (flags & NODE_ANIMATION) {
            buffer = payload_end - NODE_ANIMATION_BYTES;
            node->sprite = buffer;
        } else if (flags & NODE_SPRITE_MASK) {
            buffer = payload_end - NODE_SPRITE_BYTES;
            node->sprite = buffer;
        } else if (flags & NODE_PLAIN_SPRITE_MASK) {
            buffer = payload_end - NODE_PLAIN_SPRITE_BYTES;
            node->sprite = buffer;
        }

        if (flags & NODE_POSITION_MASK) {
            u8 *position_end = buffer;
            buffer = position_end - NODE_POSITION_BYTES;
            node->position = buffer;
        }

        return node;
    }

    if (flags & NODE_EVICTABLE) {
        return NULL;
    }
    return evict_node_and_allocate(flags, NULL);
}
