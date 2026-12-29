/* Set-up of the storage item menu: its owner and first update, its display parts and the layouts of its five
 * commands. */
#include "town/person/entity_display_owner_g00624.h"
#include "town/person.h"
#include "shared/object_node.h"
#include "shared/item_menu.h"
#include "town/shop_callbacks_api.h"

enum { STORAGE_COMMAND_COUNT = 5 };
enum { STORAGE_LONG_STRIP_PART = 30 };
enum { STORAGE_TEXTURE_ARRAY_PART = 31 };

/* Position the storage menu's long strip at (-32, -24) and its texture array at (-112, -24). */
void initialize_storage_menu_parts(StorageMenuObject *owner) {
    owner->parts[STORAGE_LONG_STRIP_PART]->handler = &owner->strips->long_list;
    owner->parts[STORAGE_LONG_STRIP_PART]->position->x = -0x20;
    owner->parts[STORAGE_LONG_STRIP_PART]->position->y = -0x18;
    owner->parts[STORAGE_TEXTURE_ARRAY_PART]->handler = owner->strips->part_31;
    owner->parts[STORAGE_TEXTURE_ARRAY_PART]->position->x = -0x70;
    owner->parts[STORAGE_TEXTURE_ARRAY_PART]->position->y = -0x18;
}

/* Prepare the storage menu graphics and palette, lay out five commands and position parts 30 and 31. */
void load_entity_display_data(StorageMenuObject *object) {
    EntityDisplayLayout *entry_data;
    s32 entry_index;

    entry_index = 0;
    copy_contiguous_display_blocks(&object->strips->short_list);
    copy_display_template_blocks(&object->strips->long_list);
    func_800B426C(object->strips->part_31);
    upload_three_color_gradient_palette(0x10, entity_display_gradient_color, entity_display_gradient_color, entity_display_gradient_color, 0, 0xA);
    entry_data = storage_menu_command_layouts;
    do {
        update_slot_menu_elements(object, entry_data, entry_index);
        entry_index += 1;
        entry_data += 1;
    } while (entry_index < STORAGE_COMMAND_COUNT);
    initialize_storage_menu_parts(object);
}

/* Binds the storage menu to its owner and sets fade_entry_to_neutral as its update. */
void bind_storage_menu_object_color_update(StorageMenuObject *object, ObjectNodeHeader *owner) {
    object->command_menu_owner = owner;
    object->owner_body = NODE_BODY(owner);
    NODE_HEADER(object)->update_callback = fade_entry_to_neutral;
}

/* Sets up a storage item menu: its owner and first update, its display parts, and its display data and palette. */
void initialize_storage_item_menu_display(StorageMenuObject *object, ObjectNodeHeader *owner) {
    bind_storage_menu_object_color_update(object, owner);
    initialize_entity_display_parts(&object->links, &object->display, &object->position);
    load_entity_display_data(object);
}
