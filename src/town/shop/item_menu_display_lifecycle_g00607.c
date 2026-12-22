/* Item menu display lifecycle. */
#include "town/shop/item_menu_display_lifecycle_g00607.h"
#include "shared/object_node.h"
#include "town/shop.h"
#include "town/system_callbacks_api.h"

/* Create a display controller and its child display object. */
ObjectNodeHeader *create_item_menu_display_controller(ItemMenuStateNode *owner, s32 display_config, s32 x, s32 y, DungeonItemEntry *item) {
    s32 init_result;
    ObjectNodeHeader *display_object;
    ItemMenuInput *state;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0);
    if (object != NULL) {
        state = NODE_BODY(object);
        state->owner = owner;
        state->callback_arg = item;
        state->display_config = display_config;
        bzero(state->entry_ids, sizeof(state->entry_ids));
        init_result = set_item_menu_flag_and_return_one(state->entry_ids, item);
        state->init_result = init_result;
        if (init_result != 0) {
            object->update_callback = handle_item_menu_input;
            display_object = create_item_menu_child_at_position(object, x, y, display_config, state->init_result, state->entry_ids);
            state->object = display_object;
            if (display_object == 0) {
                release_item_menu_display(state);
                object = NULL;
            }
        }
    }
    return object;
}

/* Set the record and global high flags, then process the stored record value. */
void release_item_menu_display(ItemMenuInput *menu_input) {
    ObjectNodeHeader *record_value;

    NODE_HEADER(menu_input)->flags |= NODE_REMOVE;
    record_value = menu_input->object;
    object_flag_block.flags |=
        OBJECT_REMOVE_PENDING;
    release_item_menu_list_object(record_value);
}
