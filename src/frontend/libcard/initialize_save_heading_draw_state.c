#include "frontend/libcard.h"

/* Connect each draw node to its command copy and the shared heading state. */
void initialize_save_heading_draw_state(CardHeadingDrawState *heading, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++) {
        s32 first_word = display_block_defaults.words[0];
        heading->links[i] = &heading->nodes[i];
        heading->blocks[i].words[0] = first_word;
        heading->blocks[i].words[1] = display_block_defaults.words[1];
        heading->blocks[i].words[2] = display_block_defaults.words[2];
        heading->blocks[i].words[3] = display_block_defaults.words[3];
        heading->nodes[i].block = &heading->blocks[i];
        heading->nodes[i].vector = &heading->common;
    }
    heading->common.unk0 = display_vector_defaults.unk0;
    heading->common.unk4 = display_vector_defaults.unk4;
    heading->common.unk8 = display_vector_defaults.unk8;
}
