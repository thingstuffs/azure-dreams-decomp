#include "frontend/libcard/message.h"

/* Sibling message files declare these templates through their own local views. */

/* Copy the display templates and place the Continue panel at (-152, -98). */
void init_card_continue_templates(CardChoiceDisplayNode *node, MenuDisplayBlock *block, DisplayPositionWords *vector)
{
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
    node->draw_commands = 0;
    node->block->fields.x = -152;
    node->block->fields.y = -98;
    node->block->fields.depth = 512;
    node->block->fields.order = 4;
}
