#include "common.h"
#include "engine/node.h"
#include "slus.h"


/* Clears caller-provided node storage and links it at the list head like allocate_list_node: next at 0x00,
 * the back-link slot at 0x04, flags at 0x1E, and the optional sprite and position records carved from the
 * storage's tail (word_count words). */
ObjectNodeHeader *initialize_runtime_node_storage(s32 flags, ObjectNodeHeader *storage, s16 word_count, ObjectNodeHeader **list_head)
{
    ObjectNodeHeader *old_head;
    /* Goes to the end of the storage, then back over the sprite and position records, whose sizes are in bytes. */
    u8 *payload_cursor = (u8 *)storage;
    ObjectNodeHeader *node;
    s32 payload_flags;

    flags |= NODE_KEEP_STORAGE;
    node = storage;
    zero_words(node, word_count);
    node->next = *list_head;
    *list_head = node;
    old_head = node->next;
    node->pprev = list_head;
    if (old_head != NULL) {
        old_head->pprev = &node->next;
    }
    node->flags = flags | NODE_ACTIVE;
    payload_cursor += word_count << 2;
    if (flags & NODE_SPRITE_MASK) {
        payload_cursor -= 0x24;
        node->sprite = (struct SpriteFrameState *)payload_cursor;
        payload_flags = flags & (NODE_POSITION_MASK & ~NODE_ANIMATION);
    } else if (flags & NODE_PLAIN_SPRITE_MASK) {
        payload_cursor -= 0x18;
        node->sprite = (struct SpriteFrameState *)payload_cursor;
        payload_flags = flags & (NODE_POSITION_MASK & ~NODE_ANIMATION);
    } else {
        payload_flags = flags & (NODE_POSITION_MASK & ~NODE_ANIMATION);
    }
    if (payload_flags != 0) {
        payload_cursor -= 0x18;
        node->position = (struct ObjectPosition *)payload_cursor;
    }
    return node;
}
