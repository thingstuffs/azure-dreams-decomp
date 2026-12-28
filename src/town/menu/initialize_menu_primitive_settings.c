#include "frontend/card/slot_details.h"
#include "common.h"
#include "frontend/card/menu_defaults.h"

/* Copies default primitive settings and configures a 512-wide menu primitive at (-160, -120). */
void initialize_menu_primitive_settings(MenuDisplayNode *node, MenuDisplayBlock *primitive, StorageVector *settings) {
    s32 setting;
    primitive->words[0] = menu_primitive_defaults[0];
    setting = menu_settings_defaults[0];
    primitive->words[1] = menu_primitive_defaults[1];
    primitive->words[2] = menu_primitive_defaults[2];
    primitive->words[3] = menu_primitive_defaults[3];
    settings->words.rotation_xy = setting;
    settings->words.rotation_z_offset_x = menu_settings_defaults[1];
    settings->words.offset_yz = menu_settings_defaults[2];
    node->block = primitive;
    node->vector = settings;
    node->draw_commands = 0;
    node->block->fields.x = -160;
    node->block->fields.y = -120;
    node->block->fields.depth = 512;
    node->block->fields.order = 4;
}
