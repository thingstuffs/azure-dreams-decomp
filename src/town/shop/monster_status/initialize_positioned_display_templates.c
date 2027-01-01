#include "common.h"
#include "shared/item_menu.h"
#include "shared/menu_display.h"
#include "town/shop/monster_status_initialization_g00634.h"

/* Attach the default display block and vector, clear the part's handler and set its X, Y, depth and drawing order 4. */
void init_positioned_display_templates(ItemMenuPart *owner, MenuDisplayBlock *display, ItemMenuDisplayPosition *vector,
                                       s32 x, MenuPartCoordinate y_arg, MenuPartCoordinate z_arg) {
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 rotation_xy;
    s32 y = y_arg.coordinate;
    s32 z = z_arg.coordinate;

    display->words[0] = display_defaults->words[0];
    display->words[1] = display_defaults->words[1];
    display->words[2] = display_defaults->words[2];
    rotation_xy = vector_defaults->rotation_xy;
    display->words[3] = display_defaults->words[3];

    vector->words.rotation_xy = rotation_xy;
    vector->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    vector->words.offset_yz = vector_defaults->offset_yz;

    owner->position = &display->fields;
    owner->vector = vector;
    owner->handler = NULL;

    owner->position->x = x;
    owner->position->y = y;
    owner->position->depth = z;
    owner->position->order = MENU_DISPLAY_ORDER_DEFAULT;
}
