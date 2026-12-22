#include "frontend/libcard.h"

/* Connect each draw node to its command copy and the shared heading state. */
void initialize_save_heading_draw_state(CardHeadingDrawState *heading, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++) {
        s32 first_word = D_8002E5D8.words[0];
        heading->links[i] = &heading->nodes[i];
        heading->blocks[i].words[0] = first_word;
        heading->blocks[i].words[1] = D_8002E5D8.words[1];
        heading->blocks[i].words[2] = D_8002E5D8.words[2];
        heading->blocks[i].words[3] = D_8002E5D8.words[3];
        heading->nodes[i].block = &heading->blocks[i];
        heading->nodes[i].vector = &heading->common;
    }
    heading->common.unk0 = D_8002E5E8.unk0;
    heading->common.unk4 = D_8002E5E8.unk4;
    heading->common.unk8 = D_8002E5E8.unk8;
}
