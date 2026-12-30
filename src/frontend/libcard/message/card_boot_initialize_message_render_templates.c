#include "frontend/libcard/message_dialog.h"
#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/menu_display.h"
#include "frontend/libcard/message.h"

/* Sets up the dialog's frame node with the default block and vector, nothing to draw yet, at x -160, y -72. */
void card_boot_initialize_message_render_templates(ItemMenuDisplayLinks *entity, MenuDisplayBlock *block,
                                                   StorageVector *vector) {
    MenuDisplayBlock *block_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 *default_rotation_xy;

    block->words[0] = block_defaults->words[0];
    default_rotation_xy = &vector_defaults->rotation_xy;
    block->words[1] = block_defaults->words[1];
    block->words[2] = block_defaults->words[2];
    block->words[3] = block_defaults->words[3];

    vector->words.rotation_xy = *default_rotation_xy;
    vector->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    vector->words.offset_yz = vector_defaults->offset_yz;

    entity->display = &block->fields;
    entity->position = vector;
    entity->draw_commands = NULL;

    entity->display->x = -160;
    entity->display->y = -72;
    entity->display->depth = 512;
    entity->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}
