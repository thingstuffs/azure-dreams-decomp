#include "frontend/libcard/message.h"

/* Sibling message files declare these templates through their own local views. */

/* Build the requested node links and copy their common display defaults. */
void card_boot_init_slot_details_nodes(CardBootSlotDetails *panel, s32 count)
{
    s32 i;
    s32 word0;
    s32 word3;

    for (i = 0; i < count; i++) {
        word0 = display_block_defaults.words[0];
        panel->pointers[i] = &panel->nodes[i];
        panel->blocks[i].words[0] = word0;
        panel->blocks[i].words[1] = display_block_defaults.words[1];
        panel->blocks[i].words[2] = display_block_defaults.words[2];
        word3 = display_block_defaults.words[3];
        panel->nodes[i].display.block = &panel->blocks[i];
        panel->nodes[i].vector = &panel->vector;
        panel->blocks[i].words[3] = word3;
    }
    panel->vector.rotation_xy = display_vector_defaults.rotation_xy;
    panel->vector.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
    panel->vector.offset_yz = display_vector_defaults.offset_yz;
}
