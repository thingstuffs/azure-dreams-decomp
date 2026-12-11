/* Item menu object lifecycle. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B0CB4. */
#include "town/shop/item_menu_object_lifecycle_g00600.h"
#include "shared/object_flags.h"
#include "town/shop.h"
#include "town/shop/state.h"
#include "town/shop/item.h"
#include "shared/game_state.h"

/* Create an object (linked at list_head when one is given) and initialize its state, releasing the state if setup fails. */
void * create_item_menu_object(ObjectNodeHeader **list_head) {
    ObjectNodeHeader *object;
    ItemMenuState *state;
    DungeonItemEntry **initializer;
    s32 count;
    void *result;

    if (list_head != 0) {
        object = allocate_list_node(0, list_head);
    } else {
        object = allocate_flagged_object_node(0);
    }

    if (object != 0) {
        initializer = GAME_STATE->item_list;
        state = NODE_BODY(object);
        state->entries = initializer;
        state->count = func_800B0718();
        state->list_head = list_head;
        count = state->count;
        if (count != 0) {
            state->last_page = (count - 1) / 10;
        }
        set_message_mode(1);
        call_message_mode_handler();
        result = create_item_menu_child_object((ItemMenuStateNode *)object);
        state->menu_object = (ItemMenuObjectNode *)result;
        if (result != 0) {
            result = create_floating_number_widget(object, 0x48, -0x5C);
            state->dual_buffer_object = result;
        }
    }
    if (object == 0 || result != 0) {
        return object;
    }
    release_item_menu_object((ItemMenuParameters *)state);
    return 0;
}

/* Marks the menu object for removal, schedules child cleanup, and resumes message and selection handling. */
void release_item_menu_object(ItemMenuParameters *parameters) {
    ItemMenuObjectNode *firstParameter = parameters->menu_object;
    NODE_HEADER(parameters)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    release_item_menu_child_object(firstParameter);
    schedule_item_menu_child_release(parameters->display_controller);
    set_advance_inner_value_callback(parameters->dual_buffer_object);
    enqueue_script_message_command();
    create_selected_town_object();
}
