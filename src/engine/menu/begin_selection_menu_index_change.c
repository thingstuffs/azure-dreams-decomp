#include "common.h"

#include "engine/menu.h"
#include "slus.h"

/* Moves the menu selection by the given step, with wrapping, and starts the animation from the old entry to the new
 * one. */
void begin_selection_menu_index_change(AnimatedSelectionMenuBody *menu, int index_delta) {
    menu->transition_tick = 0;
    if (menu->animate == animate_selection_menu_entry_spacing) {
        menu->spacing = 0x20;
        animate_selection_menu_entry_spacing(menu);
    }
    menu->previous_index = menu->selected_index;
    menu->animate = animate_selection_menu_index_transition;
    menu->selected_index = advance_index_with_single_wrap(menu->selected_index, index_delta, menu->count);
}
