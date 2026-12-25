#include "frontend/libcard/message.h"
#include "frontend/libcard/command_panel.h"

/* Build the requested node links and copy their common display defaults. */
void init_card_continue_nodes(CardCommandPanelBody *panel, s32 count)
{
    s32 i;
    s32 word0;
    s32 word3;

    for (i = 0; i < count; i++) {
        word0 = display_block_defaults.words[0];
        panel->entries[i] = &panel->nodes[i];
        panel->blocks[i].words[0] = word0;
        panel->blocks[i].words[1] = display_block_defaults.words[1];
        panel->blocks[i].words[2] = display_block_defaults.words[2];
        word3 = display_block_defaults.words[3];
        panel->nodes[i].block = &panel->blocks[i];
        panel->nodes[i].vector = &panel->node_vector;
        panel->blocks[i].words[3] = word3;
    }
    panel->node_vector.rotation_xy = display_vector_defaults.rotation_xy;
    panel->node_vector.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
    panel->node_vector.offset_yz = display_vector_defaults.offset_yz;
}
