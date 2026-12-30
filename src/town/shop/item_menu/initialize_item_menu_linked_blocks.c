#include "common.h"
#include "shared/menu_display.h"
#include "town/shop/item.h"
#include "town/menu/common/money_panel.h"

/* Attach the default display block and position vector, then start the item menu at (-60, -60) with zero vertical
 * scale. */
void init_item_menu_linked_blocks(ItemMenuDisplayLinks *links, MenuDisplayBlock *display,
                                  ItemMenuDisplayPosition *position) {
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
    links->display = &display->fields;
    links->position = position;
    links->draw_commands = NULL;
    links->display->x = -60;
    links->display->y = -60;
    links->display->depth = 512;
    links->display->scale_y = 0;
    links->position->position.offset_y = 48;
    links->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}
