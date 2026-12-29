#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/menu_display.h"
#include "engine/text.h"

/* Copy the default display block and position data into the menu node's buffers and link both to the node. Clear its
 * draw commands and set position (-160, -120), depth 512 and order 4. */
void init_menu_display_node_from_defaults(MenuDisplayNode *entity, MenuDisplayBlock *block, StorageVector *vector) {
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

    entity->block = block;
    entity->vector = vector;
    entity->draw_commands = 0;

    entity->block->fields.x = -0xA0;
    entity->block->fields.y = -0x78;
    entity->block->fields.depth = 0x200;
    entity->block->fields.order = MENU_DISPLAY_ORDER_DEFAULT;
}
