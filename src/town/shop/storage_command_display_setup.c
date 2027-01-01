/* Set-up of the storage command menu: its owner and first update, its display parts and the layouts of its five
 * commands. */
#include "town/shop/storage_command_display_setup.h"
#include "town/person.h"
#include "shared/object_node.h"
#include "shared/item_menu.h"
#include "town/shop_callbacks_api.h"

#define STORAGE_COMMAND_COUNT 5

enum StoragePart {
    STORAGE_LONG_STRIP_PART = 30,
    STORAGE_TEXTURE_ARRAY_PART = 31,
};

/* Position the command menu's long strip at (-32, -24) and its texture array at (-112, -24). */
void init_storage_command_strip_parts(StorageMenuObject *menu) {
    menu->parts[STORAGE_LONG_STRIP_PART]->handler = &menu->strips->long_list;
    menu->parts[STORAGE_LONG_STRIP_PART]->position->x = -32;
    menu->parts[STORAGE_LONG_STRIP_PART]->position->y = -24;
    menu->parts[STORAGE_TEXTURE_ARRAY_PART]->handler = menu->strips->part_31;
    menu->parts[STORAGE_TEXTURE_ARRAY_PART]->position->x = -112;
    menu->parts[STORAGE_TEXTURE_ARRAY_PART]->position->y = -24;
}

/* Prepare the command menu graphics and palette, lay out five commands and position parts 30 and 31. */
void init_storage_command_display(StorageMenuObject *object) {
    EntityDisplayLayout *entry_data;
    s32 entry_index;

    entry_index = 0;
    copy_contiguous_display_blocks(&object->strips->short_list);
    copy_display_template_blocks(&object->strips->long_list);
    copy_display_template_blocks_b(object->strips->part_31);
    upload_three_color_gradient_palette(0x10, entity_display_gradient_color, entity_display_gradient_color,
                                        entity_display_gradient_color, 0, 0xA);
    entry_data = storage_menu_command_layouts;
    do {
        init_storage_command_slot(object, entry_data, entry_index);
        entry_index += 1;
        entry_data += 1;
    } while (entry_index < STORAGE_COMMAND_COUNT);
    init_storage_command_strip_parts(object);
}

/* Binds the command menu to its owner and sets fade_entry_to_neutral as its update. */
void bind_storage_menu_object_color_update(StorageMenuObject *object, ObjectNodeHeader *owner) {
    object->command_menu_owner = owner;
    object->owner_body = NODE_BODY(owner);
    NODE_HEADER(object)->update_callback = fade_entry_to_neutral;
}

/* Sets up a storage command menu: its owner and first update, its display parts, and its display data and palette. */
void init_storage_command_menu(StorageMenuObject *object, ObjectNodeHeader *owner) {
    bind_storage_menu_object_color_update(object, owner);
    init_entity_display_parts(&object->links, &object->display, &object->position);
    init_storage_command_display(object);
}
