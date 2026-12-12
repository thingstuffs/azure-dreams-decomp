#include "frontend/libcard/message.h"
#include "frontend/libcard/command_panel.h"

/* Build the requested node links and copy their common display defaults. */
void init_card_continue_nodes(CardCommandPanelBody *owner, s32 count)
{
    s32 i;
    s32 word0;
    s32 word1;
    s32 word2;
    s32 word3;

    for (i = 0; i < count; i++) {
        word0 = display_block_defaults.words[0];
        owner->entries[i] = &owner->nodes[i];
        owner->blocks[i].words[0] = word0;
        word1 = display_block_defaults.words[1];
        owner->blocks[i].words[1] = word1;
        word2 = display_block_defaults.words[2];
        owner->blocks[i].words[2] = word2;
        word3 = display_block_defaults.words[3];
        owner->nodes[i].block = &owner->blocks[i];
        owner->nodes[i].vector = &owner->node_vector;
        owner->blocks[i].words[3] = word3;
    }
    owner->node_vector.unk0 = display_vector_defaults.unk0;
    owner->node_vector.unk4 = display_vector_defaults.unk4;
    owner->node_vector.unk8 = display_vector_defaults.unk8;
}
