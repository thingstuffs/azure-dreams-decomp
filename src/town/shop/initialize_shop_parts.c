#include "common.h"
#include "town/shop/floating_number_widget_g00612.h"

#include "town/shop/shop_window_layout_g00610.h"

/* Copy the default display block and position into the shop parts, link them to the owner and set its starting
 * place, depth and drawing order. */
void initialize_shop_parts(ItemMenuDisplayLinks *owner, MenuDisplayBlock *display, ItemMenuDisplayPosition *position) {
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 rotation_xy;

    display->words[0] = display_defaults->words[0];
    display->words[1] = display_defaults->words[1];
    display->words[2] = display_defaults->words[2];
    rotation_xy = vector_defaults->rotation_xy;
    display->words[3] = display_defaults->words[3];
    position->words.rotation_xy = rotation_xy;
    position->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    position->words.offset_yz = vector_defaults->offset_yz;
    owner->display = &display->fields;
    owner->position = position;
    owner->draw_commands = 0;
    owner->display->x = 0;
    owner->display->y = -0x6C;
    owner->display->depth = 0x200;
    owner->display->order = MENU_DISPLAY_ORDER_DEFAULT;
    owner->display->scale_y = 0;
    owner->position->position.offset_y = 0x30;
}
