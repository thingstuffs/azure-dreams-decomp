#include "frontend/libcard/message_dialog.h"
#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/menu_display.h"
#include "frontend/libcard/message.h"

/* Sets up the dialog's frame node with the default block and vector, nothing to draw yet, at x -160, y -72. */
void card_boot_initialize_message_render_templates(MenuDisplayNode *entity, MenuDisplayBlock *primary_data, StorageVector *secondary_data) {
    MenuDisplayBlock *primary_template = &display_block_defaults;
    DisplayPositionWords *secondary_template = &display_vector_defaults;
    s32 *secondary_head;

    primary_data->words[0] = primary_template->words[0];
    secondary_head = &secondary_template->rotation_xy;
    primary_data->words[1] = primary_template->words[1];
    primary_data->words[2] = primary_template->words[2];
    primary_data->words[3] = primary_template->words[3];

    secondary_data->words.rotation_xy = *secondary_head;
    secondary_data->words.rotation_z_offset_x = secondary_template->rotation_z_offset_x;
    secondary_data->words.offset_yz = secondary_template->offset_yz;

    entity->block = primary_data;
    entity->vector = secondary_data;
    entity->draw_commands = 0;

    entity->block->fields.x = -0xA0;
    entity->block->fields.y = -0x48;
    entity->block->fields.depth = 0x200;
    entity->block->fields.order = 4;
}
