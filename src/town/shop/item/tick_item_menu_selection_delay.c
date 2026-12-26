#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "town/shop/item.h"
#include "town/shop.h"

/* Animate the selection, advance its counter, and clear the callback after the delay. */
void tick_item_menu_selection_delay(ItemMenuTransition *transition) {
    s32 counter;
    s32 previous_counter;

    animate_item_menu_cursor_transition(transition);
    counter = transition->motion.row_transition_progress;
    previous_counter = counter;
    counter = counter + 1;
    transition->motion.row_transition_progress = counter;
    if (previous_counter >= transition->motion.row_transition_duration) {
        transition->motion.callback = 0;
    }
}
