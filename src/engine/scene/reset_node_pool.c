#include "common.h"
#include "engine/scene.h"
#include "slus.h"
#include "engine/node/scene_slot.h"

extern SceneNodeSlot scene_node_pool[0x100];


extern void * free_node_list_head;


extern void * active_node_list_head;

/* Initialize the node pool free list and reset the pointer tables. */
void reset_node_pool(u8 *unused_buffer)
{
    s32 index;
    SceneNodeSlot *free_node;
    SceneNodeSlot *clear_node;
    ObjectNodeHeader **slots_a_base;
    void **slots_b_base;
    ObjectNodeHeader **slot_a;
    void **slot_b;

    free_node = scene_node_pool;

    for (index = 0, clear_node = free_node; index < 0x100; index++) {
        zero_words(clear_node, 0x49);
        clear_node++;
    }

    for (index = 0xFE; index >= 0; index--) {
        free_node->header.next = &free_node[1].header;
        free_node++;
    }

    index = 0x1F;
    slots_a_base = registered_draw_objects;
    slot_a = slots_a_base + 0x1F;
    slots_b_base = registered_draw_callbacks;
    slot_b = slots_b_base + 0x1F;
    free_node->header.next = 0;
    active_node_list_head = 0;
    free_node_list_head = scene_node_pool;

    for (; index >= 0; index--) {
        *slot_b = 0;
        *slot_a = 0;
        slot_a--;
        slot_b--;
    }
}
