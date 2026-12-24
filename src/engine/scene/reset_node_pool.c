#include "common.h"
#include "engine/scene.h"
#include "slus.h"
#include "engine/node/scene_slot.h"



extern void * free_node_list_head;


extern void * active_node_list_head;

/* Initialize the node pool free list and reset the pointer tables. */
void reset_node_pool(void)
{
    s32 index;
    SceneNodeSlot *free_node;

    free_node = scene_node_pool;

    for (index = 0; index < 0x100; index++) {
        zero_words(&scene_node_pool[index], 0x49);
    }

    for (index = 0xFE; index >= 0; index--) {
        free_node->header.next = &free_node[1].header;
        free_node++;
    }

    free_node->header.next = 0;
    active_node_list_head = 0;
    free_node_list_head = scene_node_pool;

    for (index = 0x1F; index >= 0; index--) {
        registered_draw_callbacks[index] = 0;
        registered_draw_objects[index] = 0;
    }
}
