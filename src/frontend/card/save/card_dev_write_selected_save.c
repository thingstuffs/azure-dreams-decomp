#include "frontend/card/save_image.h"
#include "common.h"
#include "frontend/card/load.h"
#include "frontend/card.h"
#include "shared/object_node.h"
#include "frontend/card/server_aliases.h"

/* Writes the save to the selected slot; shows the overwrite failure notice if that fails, else refreshes the slot's
 * display and picks the next update callback. */
void card_dev_write_selected_save(CardDevSaveDestinationScreen *screen) {
    CardDevSaveWork *save = CARD_DEV_SAVE_WORK;
    ObjectNodeHeader *state_base;
    s32 written;

    init_save_header_buffer(save, screen->selection,
                            screen->mode);
    written = card_dev_write_save_via_temporary_path(screen->selection, save);
    state_base = NODE_HEADER(screen);
    if (written == 0) {
        screen->state_callback = handle_menu_selection_input;
        card_dev_show_overwrite_failure_notice(state_base);
        state_base->update_callback = install_pending_completion_callback_b;
    } else {
        card_info_set_value_and_refresh(screen->information, screen->selection);
        card_dev_refresh_slot_window_display(screen->windows[screen->selection]);
        if (CARD_DEV_SAVE_WORK->dungeon_save_marker != 0) {
            state_base->update_callback = card_dev_close_events_and_return_to_title;
        } else {
            state_base->update_callback = handle_menu_selection_input;
        }
    }
    card_dev_recheck_selected_channel();
    screen->operation_state = 0;
}
