#include "frontend/libcard/message.h"
#include "frontend/libcard/paired_choice.h"

/* Copy the two default templates, link them, and place the choice panel at (-160, -120). */
void init_card_choice_templates(CardChoiceDisplayNode *node, MenuDisplayBlock *block, DisplayPositionWords *vector) {
    MenuDisplayBlock *block_template = &display_block_defaults;
    DisplayPositionWords *vector_template = &display_vector_defaults;
    s32 *vector_head;

    block->words[0] = block_template->words[0];
    vector_head = &vector_template->rotation_xy;
    block->words[1] = block_template->words[1];
    block->words[2] = block_template->words[2];
    block->words[3] = block_template->words[3];
    vector->rotation_xy = *vector_head;
    vector->rotation_z_offset_x = vector_template->rotation_z_offset_x;
    vector->offset_yz = vector_template->offset_yz;
    node->block = block;
    node->vector = vector;
    node->draw_commands = NULL;
    node->block->fields.x = -160;
    node->block->fields.y = -120;
    node->block->fields.depth = 512;
    node->block->fields.order = MENU_DISPLAY_ORDER_DEFAULT;
}
