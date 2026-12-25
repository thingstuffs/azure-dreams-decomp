#include "frontend/libcard/paired_choice.h"
#include "frontend/libcard/message.h"

/* card_boot_create_choice_panel clears a 0xF0-byte body and requests four nodes. */

/* Sibling message files declare these templates through their own local views. */

/* Build the requested node links and copy their common display defaults. */
void init_card_choice_nodes(CardChoiceOwner *choice, s32 count)
{
    s32 i;
    s32 word0;
    s32 word3;

    for (i = 0; i < count; i++) {
        word0 = display_block_defaults.words[0];
        choice->pointers[i] = &choice->nodes[i];
        choice->blocks[i].words[0] = word0;
        choice->blocks[i].words[1] = display_block_defaults.words[1];
        choice->blocks[i].words[2] = display_block_defaults.words[2];
        word3 = display_block_defaults.words[3];
        choice->nodes[i].block = &choice->blocks[i];
        choice->nodes[i].vector = &choice->vector;
        choice->blocks[i].words[3] = word3;
    }
    choice->vector.rotation_xy = display_vector_defaults.rotation_xy;
    choice->vector.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
    choice->vector.offset_yz = display_vector_defaults.offset_yz;
}
