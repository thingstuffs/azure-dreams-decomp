#include "common.h"
#include "frontend/card.h"
#include "frontend/card/load.h"


/* Highlight the selected save destination, reset the tint of the other four windows and refresh the information
 * panel for that slot. */
void card_devkit_highlight_save_destination(CardDevSaveDestinationScreen *screen) {
    s32 i;

    i = 0;
    while (1) {
        if (i == screen->selection) {
            card_devkit_set_window_selection_marker(screen->windows[i], 1);
        } else {
            card_dev_reset_object_tint(screen->windows[i]);
        }
        i++;
        if (i >= CARD_SLOT_COUNT) {
            break;
        }
    }
    card_info_set_value_and_refresh(screen->information, screen->selection);
}
