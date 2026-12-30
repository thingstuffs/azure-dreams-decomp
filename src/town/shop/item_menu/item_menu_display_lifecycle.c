/* Item menu display lifecycle. */
#include "town/shop/item_menu/item_menu_display_lifecycle.h"
#include "shared/object_node.h"
#include "town/shop.h"
#include "town/system_callbacks_api.h"

/* Create a display controller and its child display object. */
ObjectNodeHeader *create_item_menu_display_controller(ObjectNodeHeader *owner, s32 item_index, s32 x, s32 y,
                                                      DungeonItemEntry *item) {
    s32 entry_count;
    ObjectNodeHeader *display_object;
    ItemMenuInput *menu_input;
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        menu_input = NODE_BODY(object);
        menu_input->owner = owner;
        menu_input->callback_arg = item;
        menu_input->item_index = item_index;
        bzero(menu_input->entry_ids, sizeof(menu_input->entry_ids));
        entry_count = set_single_item_menu_entry(menu_input->entry_ids, item);
        menu_input->entry_count = entry_count;
        if (entry_count != 0) {
            object->update_callback = handle_item_menu_input;
            display_object = create_item_menu_child_at_position(object, x, y, item_index, menu_input->entry_count,
                                                                menu_input->entry_ids);
            menu_input->list_node = display_object;
            if (display_object == NULL) {
                release_item_menu_display(menu_input);
                object = NULL;
            }
        }
    }
    return object;
}

/* Close the item menu controller: mark it for removal and release its list object. */
void release_item_menu_display(ItemMenuInput *menu_input) {
    ObjectNodeHeader *display_object;

    NODE_HEADER(menu_input)->flags |= NODE_REMOVE;
    display_object = menu_input->list_node;
    object_flag_block.flags |=
        OBJECT_REMOVE_PENDING;
    release_item_menu_list_object(display_object);
}
