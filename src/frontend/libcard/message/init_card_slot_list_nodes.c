#include "frontend/libcard/slot_list.h"
#include "frontend/libcard/message.h"



/* Sibling message files declare these templates through their own local views. */

/* Build the requested node links and copy their common display defaults. */
void init_card_slot_list_nodes(CardSlotWindow *window, s32 count)
{
    s32 i;
    s32 word0;
    s32 word3;

    for (i = 0; i < count; i++) {
        word0 = display_block_defaults.words[0];
        window->pointers[i] = &window->nodes[i];
        window->blocks[i].words[0] = word0;
        window->blocks[i].words[1] = display_block_defaults.words[1];
        window->blocks[i].words[2] = display_block_defaults.words[2];
        word3 = display_block_defaults.words[3];
        window->nodes[i].block = &window->blocks[i];
        window->nodes[i].vector = &window->vector;
        window->blocks[i].words[3] = word3;
    }
    window->vector.rotation_xy = display_vector_defaults.rotation_xy;
    window->vector.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
    window->vector.offset_yz = display_vector_defaults.offset_yz;
}
