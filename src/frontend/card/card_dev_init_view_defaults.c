#include "common.h"
#include "shared/menu_display.h"
#include "frontend/card/menu_defaults.h"
#include "frontend/card.h"

/* Initialize the state with default configuration blocks and fixed main settings. */
void card_dev_init_view_defaults(MenuDisplayNode *node, MenuDisplayBlock *block, StorageVector *vector) {
    s32 rotation_xy;
    block->words[0] = menu_primitive_defaults[0];
    rotation_xy = menu_settings_defaults[0];
    block->words[1] = menu_primitive_defaults[1];
    block->words[2] = menu_primitive_defaults[2];
    block->words[3] = menu_primitive_defaults[3];
    vector->words.rotation_xy = rotation_xy;
    vector->words.rotation_z_offset_x = menu_settings_defaults[1];
    vector->words.offset_yz = menu_settings_defaults[2];
    node->block = block;
    node->vector = vector;
    node->draw_commands = 0;
    node->block->fields.x = -0xA0;
    node->block->fields.y = -0x48;
    node->block->fields.depth = 0x200;
    node->block->fields.order = 4;
}
