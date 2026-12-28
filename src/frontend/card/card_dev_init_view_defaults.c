#include "common.h"
#include "shared/menu_display.h"
#include "frontend/card/menu_defaults.h"
#include "frontend/card.h"

/* Initialize the state with default configuration blocks and fixed main settings. */
void card_dev_init_view_defaults(MenuDisplayNode *node, MenuDisplayBlock *main_config, StorageVector *aux_config) {
    s32 aux_default;
    main_config->words[0] = menu_primitive_defaults[0];
    aux_default = menu_settings_defaults[0];
    main_config->words[1] = menu_primitive_defaults[1];
    main_config->words[2] = menu_primitive_defaults[2];
    main_config->words[3] = menu_primitive_defaults[3];
    aux_config->words.rotation_xy = aux_default;
    aux_config->words.rotation_z_offset_x = menu_settings_defaults[1];
    aux_config->words.offset_yz = menu_settings_defaults[2];
    node->block = main_config;
    node->vector = aux_config;
    node->draw_commands = 0;
    node->block->fields.x = -0xA0;
    node->block->fields.y = -0x48;
    node->block->fields.depth = 0x200;
    node->block->fields.order = 4;
}
