#include "common.h"
#include "shared/menu_display.h"
#include "shared/item_menu.h"
#include "town/menu/common/money_panel.h"

/* Initialize the part's position block and display vector from their templates, link them to the part, then set
 * the position. The position block is written as the template's four words. */
void init_display_blocks_at_position(ItemMenuPart *part, MenuDisplayBlock *block,
                                     ItemMenuDisplayPosition *display_position, s32 x, MenuPartCoordinate y_arg) {
    s32 y = y_arg.coordinate;
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 rotation_xy;

    block->words[0] = display_defaults->words[0];
    block->words[1] = display_defaults->words[1];
    block->words[2] = display_defaults->words[2];
    rotation_xy = vector_defaults->rotation_xy;
    block->words[3] = display_defaults->words[3];

    display_position->words.rotation_xy = rotation_xy;
    display_position->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    display_position->words.offset_yz = vector_defaults->offset_yz;

    part->position = &block->fields;
    part->vector = display_position;
    part->handler = NULL;

    part->position->order = MENU_DISPLAY_ORDER_DEFAULT;
    part->position->x = x + 128;
    part->position->y = y;
    part->position->depth = 512;
}
