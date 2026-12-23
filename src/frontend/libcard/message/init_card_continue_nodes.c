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
    panel->node_vector.unk0 = display_vector_defaults.unk0;
    panel->node_vector.unk4 = display_vector_defaults.unk4;
    panel->node_vector.unk8 = display_vector_defaults.unk8;
}
