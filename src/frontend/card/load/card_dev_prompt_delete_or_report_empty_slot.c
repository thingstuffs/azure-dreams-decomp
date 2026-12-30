#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save.h"
#include "frontend/card/save_operation.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/message.h"
#include "shared/object_node.h"

/* For an occupied slot, ask for deletion confirmation and schedule the answer handler. For an empty slot, show the
 * no-save notice and schedule a return to menu input. */
void card_dev_prompt_delete_or_report_empty_slot(CardSaveOperationBody *task) {
    ObjectNodeHeader *owner = NODE_HEADER(task);

    if (card_slot_header_cache[task->entry_index].marker != 0) {
        task->completion_callback = card_dev_handle_delete_answer;
        card_dev_show_delete_confirmation(owner, &task->dialog_answer);
        owner->update_callback = card_dev_poll_status_and_dismiss_dialog;
        return;
    }
    task->completion_callback = card_dev_handle_load_and_manage_input;
    card_dev_show_no_saved_game_notice(owner);

    owner->update_callback = card_dev_poll_status_and_dismiss_dialog;
}
