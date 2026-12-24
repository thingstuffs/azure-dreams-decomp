#include "frontend/card/save_slot.h"
#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/message.h"
#include "frontend/card/save.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/save_operation.h"

/* Arm the task's next callback: ready slot -> attach the sub-object, otherwise detach it. */
void select_card_slot_message(CardSaveOperationBody *task)
{
    ObjectNodeHeader *owner;
    void (*callback)(CardSaveOperationBody *menu);

    owner = NODE_HEADER(task);
    if (card_slot_header_cache[task->entry_index].marker != 0) {
        task->countdown = 1;
        card_dev_show_loading_progress(owner, &task->state);
        callback = card_dev_save_wait_countdown;
        task->state = 1;
    } else {
        task->completion_callback = handle_object_menu_input;
        card_dev_show_no_saved_game_notice(owner);
        callback = card_dev_poll_save_result_and_resume_menu_input;
    }
    NODE_HEADER(task)->update_callback = callback;
}
