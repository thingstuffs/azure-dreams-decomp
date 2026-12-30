#include "shared/menu_display.h"
#include "town/shop/storage_menu.h"

#include "town/shop/storage_command_display_setup.h"

/* The renderer uses the links as the parent display node and walks each following part as a separate child node. */
void initialize_entity_display_parts(ItemMenuDisplayLinks *links, MenuDisplayBlock *part, ItemMenuDisplayPosition *vector) {
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 rotation_xy;

    part->words[0] = display_defaults->words[0];
    part->words[1] = display_defaults->words[1];
    part->words[2] = display_defaults->words[2];
    rotation_xy = vector_defaults->rotation_xy;
    part->words[3] = display_defaults->words[3];

    vector->words.rotation_xy = rotation_xy;
    vector->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    vector->words.offset_yz = vector_defaults->offset_yz;

    links->display = &part->fields;
    links->position = vector;
    links->draw_commands = 0;

    links->display->color.c.r = 0;
    links->display->color.c.g = 0;
    links->display->color.c.b = 0;
    links->display->x = 0;
    links->display->y = 0;
    links->display->depth = 0x200;
    links->display->scale_y = 0x1000;
    links->position->position.offset_y = 0x30;
    links->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}
