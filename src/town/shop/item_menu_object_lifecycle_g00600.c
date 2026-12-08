/* Item menu object lifecycle. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B0CB4. */
#include "town/shop/item_menu_object_lifecycle_g00600.h"
#include "shared/object_flags.h"
#include "town/shop.h"
#include "town/shop/state.h"
#include "town/shop/item.h"
#include "shared/game_state.h"

/* Create an object and initialize its state, releasing the state if setup fails. */
void * create_item_menu_object(s32 selector) {
    void *object;
    S_800AE324_0 *state;
    DungeonItemEntry **initializer;
    s32 count;
    void *result;

    if (selector != 0) {
        object = allocate_list_node(0, selector);
    } else {
        object = allocate_flagged_object_node(0);
    }

    if (object != 0) {
        initializer = GAME_STATE->item_list;
        state = NODE_BODY(object);
        state->unk_20 = initializer;
        state->unk_1C = func_800B0718();
        state->unk_74 = selector;
        count = state->unk_1C;
        if (count != 0) {
            state->unk_14 = (count - 1) / 10;
        }
        set_message_mode(1);
        call_message_mode_handler();
        result = create_item_menu_child_object(object);
        ((ItemMenuParameters *)state)->menu_object = result;
        if (result != 0) {
            result = create_floating_number_widget(object, 0x48, -0x5C);
            state->unk_08 = result;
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
