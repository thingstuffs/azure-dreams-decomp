/* Item menu object lifecycle. */
#include "town/shop/item_menu/item_menu_object_lifecycle.h"
#include "shared/object_flags.h"
#include "town/shop.h"
#include "town/shop/state.h"
#include "town/shop/item.h"
#include "shared/game_state.h"
#include "town/shop/item_lookup.h"

/* Create an object (linked at list_head when one is given) and initialize its state, releasing the state if setup fails. */
ObjectNodeHeader *create_item_menu_object(ObjectNodeHeader **list_head) {
    ObjectNodeHeader *object;
    ItemMenuState *menu_state;
    DungeonItemEntry **items;
    s32 count;
    void *result;

    if (list_head != NULL) {
        object = alloc_list_node(0, list_head);
    } else {
        object = alloc_flagged_object_node(0);
    }

    if (object != NULL) {
        items = GAME_STATE->item_list;
        menu_state = NODE_BODY(object);
        menu_state->entries = items;
        menu_state->count = count_town_items_at_fixed_table_b();
        menu_state->list_head = list_head;
        count = menu_state->count;
        if (count != 0) {
            menu_state->last_page = (count - 1) / ITEM_MENU_PAGE_SIZE;
        }
        set_message_mode(MESSAGE_MODE_MENU);
        call_message_mode_handler();
        menu_state->menu_object = create_item_menu_child_object(object);
        result = menu_state->menu_object;
        if (result != NULL) {
            result = create_floating_number_widget(object, 72, -92);
            menu_state->number_widget = result;
        }
    }
    if (object == NULL || result != NULL) {
        return object;
    }
    release_item_menu_object(menu_state);
    return NULL;
}

/* Marks the menu object for removal, schedules child cleanup, and resumes message and selection handling. */
void release_item_menu_object(ItemMenuState *menu_state) {
    ItemMenuObjectNode *child = menu_state->menu_object;
    NODE_MARK_REMOVE(menu_state);
    release_item_menu_child_object(child);
    schedule_item_menu_child_release(menu_state->display_controller);
    set_advance_inner_value_callback(menu_state->number_widget);
    enqueue_script_message_command();
    check_and_carry_selected_item();
}
