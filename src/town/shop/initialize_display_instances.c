#include "common.h"
#include "shared/menu_display.h"
#include "shared/item_menu.h"

/* Initialize and attach the display block and display position from the defaults, then apply their placement values. */
void initialize_display_instances(ItemMenuDisplayLinks *owner, MenuDisplayBlock *block, ItemMenuDisplayPosition *position) {
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 rotation_xy;

    block->words[0] = display_defaults->words[0];
    block->words[1] = display_defaults->words[1];
    block->words[2] = display_defaults->words[2];
    rotation_xy = vector_defaults->rotation_xy;
    block->words[3] = display_defaults->words[3];

    position->words.rotation_xy = rotation_xy;
    position->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    position->words.offset_yz = vector_defaults->offset_yz;

    owner->display = &block->fields;
    owner->position = position;
    owner->draw_commands = 0;

    owner->display->x = -60;
    owner->display->y = -92;
    owner->display->depth = 0x200;
    owner->display->scale_y = 0;
    owner->position->position.offset_y = 0x30;
    owner->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}
