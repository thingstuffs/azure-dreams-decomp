/* Scene-node initialization in caller storage, active-list linking and optional tail allocation. */
#include "common.h"
#include "shared/object_node.h"
#include "engine/scene.h"
#include "slus.h"



inline s32 inline_fn(s32 value)
{
    return value;
}

/* Initializes a node, links it at the active list head, and assigns optional tail storage. */
void *initialize_scene_object_in_buffer(s32 flags, void *buffer, s16 word_count)
{
    ObjectNodeHeader *old_head;
    s32 *tail;
    ObjectNodeHeader *node;

    flags |= NODE_KEEP_STORAGE;
    node = buffer;
    zero_words(node, word_count);
    old_head = active_node_list_head;
    active_node_list_head = node;
    node->pprev = 0;
    node->next = old_head;
    if (old_head != 0) {
        old_head->pprev = &node->next;
    }
    node->flags = inline_fn(flags) | 0x4000;
    tail = buffer;
    tail += word_count;
    if (flags & NODE_SPRITE_MASK) {
        tail -= NODE_SPRITE_BYTES / 4;
        node->sprite = tail;
    } else if (flags & NODE_PLAIN_SPRITE_MASK) {
        tail -= NODE_PLAIN_SPRITE_BYTES / 4;
        node->sprite = tail;
    }
    if (0x57 & flags) {
        tail -= NODE_POSITION_BYTES / 4;
        node->position = tail;
    }
    return node;
}
