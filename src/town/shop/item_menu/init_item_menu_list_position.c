#include "common.h"
#include "town/shop/item.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "town/shop/floating_number_widget_g00612.h"
#include "shared/direction.h"

/* Copies two templates into linked records and initializes position and offset vectors. */
void init_item_menu_list_position(ItemMenuListMotion *motion, ItemMenuDisplayLinks *config, MenuDisplayBlock *display,
                                  ItemMenuDisplayPosition *position, s32 x, s32 y) {
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 *display_words = display->words;
    s32 first_word;

    display_words[0] = display_defaults->words[0];
    display_words[1] = display_defaults->words[1];
    display_words[2] = display_defaults->words[2];
    first_word = vector_defaults->rotation_xy;
    display_words[3] = display_defaults->words[3];
    position->words.rotation_xy = first_word;
    position->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    position->words.offset_yz = vector_defaults->offset_yz;
    config->position = position;
    config->display = &display->fields;
    config->draw_commands = 0;
    config->position->position.rotation_y = -ANGLE_QUARTER_TURN;
    config->display->x = x;
    config->display->y = y;
    config->display->depth = 0x400;
    config->display->order = MENU_DISPLAY_ORDER_DEFAULT;
    motion->initial_x = x;
    motion->initial_y = y;
    motion->initial_depth = 0x400;
    if (x < 0) {
        motion->distance_x = 0x30 - x;
    } else {
        motion->distance_x = -0x60 - x;
    }
    motion->distance_y = -0x40 - y;
    motion->distance_depth = -0x200;
}
