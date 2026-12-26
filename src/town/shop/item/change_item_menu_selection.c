#include "common.h"
#include "shared/object_node.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "slus.h"
#include "town/shop/item.h"

/* Update the selection and install its delay callback when the row changes. */
void change_item_menu_selection(ObjectNodeHeader *object, s32 value_arg, s32 reset_value) {
    s32 new_value;
    ItemMenuTransition *state;

    state = NODE_BODY(object);
    new_value = advance_index_with_single_wrap(state->motion.selected_row, value_arg, state->motion.entry_count);
    if (new_value != state->motion.selected_row) {
        state->motion.selected_row = new_value;
        state->motion.row_transition_duration = reset_value;
        state->motion.row_transition_progress = 0;
        state->motion.callback = tick_item_menu_selection_delay;
        state->motion.previous_row = state->motion.selected_row;
    }
}
