#include "common.h"
#include "frontend/libcard/message.h"

/* Initialize and link two template blocks, applying defaults and a slot-based offset. */
void card_boot_initialize_slot_window_frame(CardChoiceDisplayNode *node, MenuDisplayBlock *primary, DisplayPositionWords *secondary, s32 slot_index) {
    MenuDisplayBlock *primary_template = &display_block_defaults;
    DisplayPositionWords *secondary_template = &display_vector_defaults;
    s32 *secondary_head;

    primary->words[0] = primary_template->words[0];
    secondary_head = &secondary_template->rotation_xy;
    primary->words[1] = primary_template->words[1];
    primary->words[2] = primary_template->words[2];
    primary->words[3] = primary_template->words[3];

    secondary->rotation_xy = *secondary_head;
    secondary->rotation_z_offset_x = secondary_template->rotation_z_offset_x;
    secondary->offset_yz = secondary_template->offset_yz;

    node->block = primary;
    node->vector = secondary;
    node->draw_commands = 0;

    node->block->fields.x = -0xA0;
    node->block->fields.y = (slot_index * 0x18) - 0x78;
    node->block->fields.depth = 0x200;
    node->block->fields.order = 4;
}
