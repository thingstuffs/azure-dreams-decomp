#include "frontend/libcard/message.h"
#include "frontend/libcard/paired_choice.h"

/* Copy the two default templates, link them, and place the choice panel at (-160, -120). */
void init_card_choice_templates(CardChoiceDisplayNode *entry, MenuDisplayBlock *block, DisplayPositionWords *vector)
{
    MenuDisplayBlock *block_template = &display_block_defaults;
    DisplayPositionWords *vector_template = &display_vector_defaults;
    s32 *vector_head;

    block->words[0] = block_template->words[0];
    vector_head = &vector_template->unk0;
    block->words[1] = block_template->words[1];
    block->words[2] = block_template->words[2];
    block->words[3] = block_template->words[3];
    vector->unk0 = *vector_head;
    vector->unk4 = vector_template->unk4;
    vector->unk8 = vector_template->unk8;
    entry->block = block;
    entry->vector = vector;
    entry->payload.word = 0;
    entry->block->fields.x = -160;
    entry->block->fields.y = -120;
    entry->block->fields.depth = 512;
    entry->block->fields.mode = 4;
}
