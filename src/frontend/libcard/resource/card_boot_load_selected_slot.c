#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/resource.h"
#include "main.h"
#include "main/data.h"
#include "frontend/card.h"
#include "frontend/card/save_image.h"
#include "shared/object_node.h"

/* Loads the selected save and goes on to the scene change, or shows a failure notice and returns to the slot
 * selection. */
void card_boot_load_selected_slot(CardSlotMenuState *menu) {
    void (*next_callback)();
    s32 result;
    ObjectNodeHeader *owner;

    result = card_boot_load_save_and_clear_marker(menu->selected_slot, CARD_SAVE_IMAGE, 1);
    owner = NODE_HEADER(menu);
    if (result == 0) {
        menu->saved_callback = card_boot_handle_slot_selection_input;
        card_boot_show_load_failure_notice(owner);
        next_callback = card_boot_restore_saved_selection_callback;
    } else {
        noop_card_save_hook(CARD_SAVE_IMAGE);
        next_callback = card_boot_finish_slot_load_and_change_scene;
    }
    NODE_HEADER(menu)->update_callback = next_callback;
    card_boot_recheck_selected_channel();
    menu->progress_dialog_active = 0;
}
