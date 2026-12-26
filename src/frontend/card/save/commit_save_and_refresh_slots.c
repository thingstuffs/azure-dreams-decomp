#include "frontend/card/save_image.h"
#include "common.h"
#include "frontend/card.h"
#include "shared/object_node.h"
#include "frontend/card/service.h"
#include "frontend/card/save.h"
#include "frontend/card/save_operation.h"
#include "frontend/card/server_aliases.h"


/* Runs two card checks and processes five object entries; installs menu and message callbacks on failure. */
void commit_save_and_refresh_slots(CardSaveOperationBody *menu) {
    CardDevSaveWork *save = CARD_DEV_SAVE_WORK;
    s32 index;
    s32 *selected;
    ObjectNodeHeader *node_header;

    if (read_and_update_indexed_record(menu->saved_entry_index, save) != 0) {
        save->dungeon_save_marker = 0;
        selected = &menu->entry_index;
        if (card_dev_write_save_via_temporary_path(*selected, save) != 0) {
            card_dev_no_op_save(CARD_DEV_SAVE_WORK);
            card_dev_cache_slot_summary();
            for (index = 0; index < 5; index++) {
                card_dev_refresh_slot_window_display(menu->windows[index]);
            }
            refresh_save_slot_selection_and_resume_menu_input(menu);
            reset_card_selection_state();
            menu->state = 0;
            return;
        }
    }
    node_header = NODE_HEADER(menu);
    menu->completion_callback = handle_object_menu_input;
    card_dev_show_copy_failure_notice(node_header);
    node_header->update_callback = install_pending_completion_callback;
    reset_card_selection_state();
    menu->state = 0;
}
