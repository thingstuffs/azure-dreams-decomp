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
    panel->vector.unk0 = display_vector_defaults.unk0;
    panel->vector.unk4 = display_vector_defaults.unk4;
    panel->vector.unk8 = display_vector_defaults.unk8;
}
