#include "common.h"
#include "frontend/libcard/message.h"

/* Initialize and link two template blocks, applying defaults and a slot-based offset. */
void card_boot_initialize_slot_window_frame(CardChoiceDisplayNode *node, MenuDisplayBlock *block,
                                            DisplayPositionWords *vector, s32 slot_index) {
    MenuDisplayBlock *block_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 *default_rotation_xy;

    block->words[0] = block_defaults->words[0];
    default_rotation_xy = &vector_defaults->rotation_xy;
    block->words[1] = block_defaults->words[1];
    block->words[2] = block_defaults->words[2];
    block->words[3] = block_defaults->words[3];

    vector->rotation_xy = *default_rotation_xy;
    vector->rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    vector->offset_yz = vector_defaults->offset_yz;

    node->block = block;
    node->vector = vector;
    node->draw_commands = NULL;

    node->block->fields.x = -160;
    node->block->fields.y = (slot_index * 24) - 120;
    node->block->fields.depth = 512;
    node->block->fields.order = MENU_DISPLAY_ORDER_DEFAULT;
}
