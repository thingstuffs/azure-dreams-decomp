/* Save copy completion. */
#include "frontend/card/save_copy_completion_g00392.h"
#include "frontend/card/save_image.h"
#include "frontend/libcard_callbacks_api.h"
#include "shared/object_node.h"
#include "main.h"
#include "frontend/card.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"


/* Write the title and icon for the selected slot into the same save image. */
void initialize_save_description(struct CardSaveImage *save, s32 record_index)
{
    card_boot_build_save_description(save, record_index);
    card_boot_store_save_icon_clut_and_frames(save, record_index);
}

/* Copies the source slot's save to the selected slot with a new title and icon; on success refreshes the five slot
 * windows, else shows the copy failure notice. */
void write_save_and_refresh_slot_windows(CardSlotMenuState *menu) {
    ObjectNodeHeader *window;
    s32 window_index;

    if (card_boot_load_save_and_clear_marker(menu->copy_source_slot, CARD_SAVE_IMAGE, 0) != 0) {
        initialize_save_description(CARD_SAVE_IMAGE, menu->selected_slot);
        if (card_boot_write_save_via_temporary_path(menu->selected_slot, CARD_SAVE_IMAGE) != 0) {
            no_op_card_hook(CARD_SAVE_IMAGE);
            card_boot_refresh_directory_summary();
            for (window_index = 0; window_index < CARD_SLOT_COUNT; window_index++) {
                window = menu->slots[window_index];
                card_boot_refresh_slot_window(window);
            }
            card_boot_resume_menu_after_slot_refresh(menu);
            card_boot_recheck_selected_channel();
            menu->progress_dialog_active = 0;
            return;
        }
    }
    menu->saved_callback = card_boot_resume_menu_after_slot_refresh;
    card_boot_show_copy_failure_notice(NODE_HEADER(menu));
    NODE_HEADER(menu)->update_callback = card_boot_restore_saved_selection_callback;
    card_boot_recheck_selected_channel();
    menu->progress_dialog_active = 0;
}
