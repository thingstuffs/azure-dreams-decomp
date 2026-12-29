#include "common.h"
#include "town/menu/catalog.h"

/* Initialize the header and its two records from default templates. */
void initialize_catalog_view_records(ItemMenuDisplayLinks *header, MenuDisplayBlock *primary_record,
                                     ItemMenuDisplayPosition *secondary_record) {
    MenuDisplayBlock *primary_defaults = &display_block_defaults;
    DisplayPositionWords *secondary_defaults = &display_vector_defaults;
    s32 *default_word;

    primary_record->words[0] = primary_defaults->words[0];
    default_word = &secondary_defaults->rotation_xy;
    primary_record->words[1] = primary_defaults->words[1];
    primary_record->words[2] = primary_defaults->words[2];
    primary_record->words[3] = primary_defaults->words[3];

    secondary_record->words.rotation_xy = *default_word;
    secondary_record->words.rotation_z_offset_x = secondary_defaults->rotation_z_offset_x;
    secondary_record->words.offset_yz = secondary_defaults->offset_yz;

    header->display = &primary_record->fields;
    header->position = secondary_record;
    header->draw_commands = NULL;

    header->display->x = -0xA0;
    header->display->y = -0x78;
    header->display->depth = 0x200;
    header->display->order = MENU_DISPLAY_ORDER_CATALOG;
    header->position->position.rotation_x = 0;
    header->position->position.rotation_y = 0;
    header->position->position.rotation_z = 0;
}
