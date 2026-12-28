#include "common.h"
#include "shared/menu_display.h"
#include "town/shop/item.h"
#include "town/shop/floating_number_widget_g00612.h"

/* Initialize two linked data blocks from templates and set their default fields. */
void initialize_item_menu_linked_blocks(ItemMenuDisplayLinks *links, StorageDisplayBlock *primary, ItemMenuDisplayPosition *secondary) {
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 first_word;

    primary->words[0] = display_defaults->words[0];
    primary->words[1] = display_defaults->words[1];
    primary->words[2] = display_defaults->words[2];
    first_word = vector_defaults->rotation_xy;
    primary->words[3] = display_defaults->words[3];
    secondary->words.rotation_xy = first_word;
    secondary->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    secondary->words.offset_yz = vector_defaults->offset_yz;
    links->display = &primary->display;
    links->position = secondary;
    links->draw_commands = 0;
    links->display->x = -60;
    links->display->y = -60;
    links->display->depth = 0x200;
    links->display->scale_y = 0;
    links->position->position.offset_y = 0x30;
    links->display->order = 4;
}
