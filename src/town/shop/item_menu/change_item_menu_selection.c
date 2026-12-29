#include "common.h"
#include "shared/object_node.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "slus.h"
#include "town/shop/item.h"

/* Update the selection and install its delay callback when the row changes. */
void change_item_menu_selection(ObjectNodeHeader *object, s32 row_step, s32 transition_duration) {
    s32 new_row;
    ItemMenuTransition *transition;

    transition = NODE_BODY(object);
    new_row = advance_index_with_single_wrap(transition->motion.selected_row, row_step, transition->motion.entry_count);
    if (new_row != transition->motion.selected_row) {
        transition->motion.selected_row = new_row;
        transition->motion.row_transition_duration = transition_duration;
        transition->motion.row_transition_progress = 0;
        transition->motion.callback = tick_item_menu_selection_delay;
        transition->motion.previous_row = transition->motion.selected_row;
    }
}
