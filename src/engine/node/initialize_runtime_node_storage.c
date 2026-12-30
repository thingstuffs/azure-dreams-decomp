#include "common.h"
#include "engine/node.h"
#include "slus.h"

/* Clears caller-provided node storage, links it at the list head marked NODE_KEEP_STORAGE, and places the sprite and
 * position records that node_flags asks for at its end. */
ObjectNodeHeader *init_runtime_node_storage(s32 node_flags, ObjectNodeHeader *storage, s16 word_count,
                                            ObjectNodeHeader **list_head) {
    ObjectNodeHeader *old_head;
    /* Goes to the end of the storage, then back over the sprite and position records, whose sizes are in bytes. */
    void *payload_cursor = storage;
    u8 *payload_end = payload_cursor;
    ObjectNodeHeader *node;
    s32 payload_flags;

    node_flags |= NODE_KEEP_STORAGE;
    node = storage;
    zero_words(node, word_count);
    node->next = *list_head;
    *list_head = node;
    old_head = node->next;
    node->pprev = list_head;
    if (old_head != NULL) {
        old_head->pprev = &node->next;
    }
    node->flags = node_flags | NODE_ACTIVE;
    payload_end += word_count << 2;
    payload_cursor = payload_end;
    if (node_flags & NODE_SPRITE_MASK) {
        payload_cursor = payload_end - NODE_SPRITE_BYTES;
        node->sprite = payload_cursor;
        payload_flags = node_flags & (NODE_POSITION_MASK & ~NODE_ANIMATION);
    } else if (node_flags & NODE_PLAIN_SPRITE_MASK) {
        payload_cursor = payload_end - NODE_PLAIN_SPRITE_BYTES;
        node->sprite = payload_cursor;
        payload_flags = node_flags & (NODE_POSITION_MASK & ~NODE_ANIMATION);
    } else {
        payload_flags = node_flags & (NODE_POSITION_MASK & ~NODE_ANIMATION);
    }
    if (payload_flags != 0) {
        u8 *position_end = payload_cursor;

        payload_cursor = position_end - NODE_POSITION_BYTES;
        node->position = payload_cursor;
    }
    return node;
}
