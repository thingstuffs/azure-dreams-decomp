#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save.h"
#include "frontend/card/save_operation.h"

/* Refreshes the five slot highlights and the information panel; outside slot_mode 1 also moves the command selection
 * to option_index. */
void card_devkit_refresh_save_slot_selection(CardSaveOperationBody *menu) {
    s32 show_marker;
    s32 i;

    if (menu->slot_mode == CARD_FOCUS_SLOTS) {
        show_marker = 1;
    } else {
        card_dev_start_command_selection_transition(menu->options, menu->option_index);
        show_marker = 0;
    }
    i = 0;
    while (1) {
        if (i == menu->entry_index) {
            card_devkit_set_window_selection_marker(menu->windows[i], show_marker);
        } else {
            card_dev_reset_object_tint(menu->windows[i]);
        }
        i++;
        if (i >= CARD_SLOT_COUNT) {
            break;
        }
    }
    card_info_set_value_and_refresh(menu->information, menu->entry_index);
}
