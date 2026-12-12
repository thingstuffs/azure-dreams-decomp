#include "frontend/libcard.h"

/* Connect each draw node to its command copy and the shared heading state. */
void initialize_save_heading_draw_state(CardHeadingDrawState *work, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++) {
        s32 first_word = D_8002E5D8.words[0];
        work->links[i] = &work->nodes[i];
        work->blocks[i].words[0] = first_word;
        work->blocks[i].words[1] = D_8002E5D8.words[1];
        work->blocks[i].words[2] = D_8002E5D8.words[2];
        work->blocks[i].words[3] = D_8002E5D8.words[3];
        work->nodes[i].block = &work->blocks[i];
        work->nodes[i].vector = &work->common;
    }
    work->common.unk0 = D_8002E5E8.unk0;
    work->common.unk4 = D_8002E5E8.unk4;
    work->common.unk8 = D_8002E5E8.unk8;
}
