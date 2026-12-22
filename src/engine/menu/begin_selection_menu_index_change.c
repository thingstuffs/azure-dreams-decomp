#include "common.h"

#include "engine/menu.h"
#include "slus.h"

/* Resets the object's transition state, switches callbacks, and advances its saved value. */
void begin_selection_menu_index_change(AnimatedSelectionMenuBody *menu, int index_delta)
{
    menu->transition_tick = 0;
    if (menu->animate == animate_selection_menu_entry_spacing) {
        menu->spacing = 0x20;
        animate_selection_menu_entry_spacing(menu);
    }
    menu->previous_index = menu->selected_index;
    menu->animate = animate_selection_menu_index_transition;
    menu->selected_index = advance_index_with_single_wrap(menu->selected_index, index_delta, menu->count);
}
