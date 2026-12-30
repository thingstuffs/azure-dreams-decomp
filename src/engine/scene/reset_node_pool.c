#include "common.h"
#include "engine/scene.h"
#include "slus.h"
#include "engine/node/scene_slot.h"

/* Initialize the node pool free list and reset the pointer tables. */
void reset_node_pool(void) {
    s32 index;
    SceneNodeSlot *free_node;

    free_node = scene_node_pool;

    for (index = 0; index < 0x100; index++) {
        zero_words(&scene_node_pool[index], SCENE_NODE_WORDS);
    }

    for (index = 0xFE; index >= 0; index--) {
        free_node->header.next = &free_node[1].header;
        free_node++;
    }

    free_node->header.next = NULL;
    active_node_list_head = NULL;
    free_node_list_head = &scene_node_pool[0].header;

    for (index = DRAW_CALLBACK_COUNT - 1; index >= 0; index--) {
        registered_draw_callbacks[index] = NULL;
        registered_draw_objects[index] = NULL;
    }
}
