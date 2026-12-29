#include "frontend/card/save_slot.h"
#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/message.h"
#include "frontend/card/save.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/save_operation.h"

/* Show loading progress and start the countdown for an occupied slot, or show the no-saved-game notice for an empty
 * one. */
void card_dev_start_slot_load_or_report_empty(CardSaveOperationBody *task)
{
    ObjectNodeHeader *owner;
    void (*callback)(CardSaveOperationBody *menu);

    owner = NODE_HEADER(task);
    if (card_slot_header_cache[task->entry_index].marker != 0) {
        task->countdown = 1;
        card_dev_show_loading_progress(owner, &task->progress_dialog_active);
        callback = card_dev_wait_before_slot_load;
        task->progress_dialog_active = 1;
    } else {
        task->completion_callback = card_dev_handle_load_and_manage_input;
        card_dev_show_no_saved_game_notice(owner);
        callback = card_dev_poll_save_result_and_resume_menu_input;
    }
    NODE_HEADER(task)->update_callback = callback;
}
