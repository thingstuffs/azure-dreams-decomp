#include "town/person/four_slot_object_owner_g00628.h"
#include "town/menu.h"
#include "town/person.h"
#include "town/shop.h"
#include "shared/object_node.h"

/* Sets up the display parts of a storage menu: frames, strips, cursor pair, item columns and cursor, then refreshes
 * the display. */
void initialize_storage_owner_menu_parts(StorageMenuObject *obj) {
    s32 slot_index;

    for (slot_index = 0; slot_index < ITEM_PART_LEFT_PANEL; slot_index++) {
        obj->parts[slot_index]->handler = item_menu_slot_draw_commands;
        obj->parts[slot_index]->position->x = slot_index << 7;
    }

    func_800B3558(obj->strips);

    for (slot_index = ITEM_PART_LEFT_PANEL; slot_index < ITEM_PART_PANELS_END; slot_index++) {
        obj->parts[slot_index]->handler = obj->strips;
        obj->parts[slot_index]->position->x = (slot_index - ITEM_PART_LEFT_PANEL) << 7;
    }

    position_storage_menu_cursor_pair(obj);
    arrange_ten_objects_in_menu_columns(&obj->parts[ITEM_PART_ICON_BASE]);
    func_800B49A8(&obj->parts[ITEM_PART_NAME_BASE]);
    func_800B4A60(obj->parts);
    func_800B474C(&obj->parts[ITEM_PART_LABEL_BASE]);
    initialize_storage_cursor(obj);
    update_storage_display(obj);
}

/* Binds the storage menu object to its owner node and gives it advance_storage_open_ramp as its update. */
void bind_storage_display_object(StorageMenuObject *object, ObjectNodeHeader *owner) {
    object->storage_list_owner = owner;
    object->owner_body = NODE_BODY(owner);
    NODE_HEADER(object)->update_callback = advance_storage_open_ramp;
}

/* Bind the storage list to its owner, install the opening animation and set up the display for ten items per page. */
void initialize_storage_owner_menu_display(StorageMenuObject *object, ObjectNodeHeader *owner) {
    bind_storage_display_object(object, owner);
    initialize_storage_display_links(&object->links, &object->display, &object->position);
    initialize_storage_owner_menu_parts(object);
}
