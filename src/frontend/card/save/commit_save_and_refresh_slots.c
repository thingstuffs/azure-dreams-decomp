#include "frontend/card/save_image.h"
#include "common.h"
#include "frontend/card.h"
#include "shared/object_node.h"
#include "frontend/card/service.h"
#include "frontend/card/save.h"
#include "frontend/card/save_operation.h"
#include "frontend/card/server_aliases.h"


/* Copies the saved_entry_index save to the selected slot without its dungeon save marker; refreshes the five slot
 * windows, or shows the copy failure notice. */
void copy_save_between_slots_and_refresh(CardSaveOperationBody *menu) {
    CardDevSaveWork *save = CARD_DEV_SAVE_WORK;
    s32 index;
    s32 *selected;
    ObjectNodeHeader *node_header;

    if (card_dev_read_save_and_rewrite_header(menu->saved_entry_index, save) != 0) {
        save->dungeon_save_marker = 0;
        selected = &menu->entry_index;
        if (card_dev_write_save_via_temporary_path(*selected, save) != 0) {
            card_dev_no_op_save(CARD_DEV_SAVE_WORK);
            card_dev_cache_slot_summary();
            for (index = 0; index < CARD_SLOT_COUNT; index++) {
                card_dev_refresh_slot_window_display(menu->windows[index]);
            }
            refresh_save_slot_selection_and_resume_menu_input(menu);
            card_dev_recheck_selected_channel();
            menu->progress_dialog_active = 0;
            return;
        }
    }
    node_header = NODE_HEADER(menu);
    menu->completion_callback = card_dev_handle_load_and_manage_input;
    card_dev_show_copy_failure_notice(node_header);
    node_header->update_callback = install_pending_completion_callback;
    card_dev_recheck_selected_channel();
    menu->progress_dialog_active = 0;
}
