#include "shared/object_node.h"
#include "frontend/card/save_operation.h"
#include "frontend/card/save_slot.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/message.h"
#include "frontend/card/save.h"
#include "frontend/card/server_aliases.h"

/* Remember an occupied slot as the copy source and go on to the destination. If empty, show the no-save notice and wait
 * for it to close. */
void card_dev_select_copy_source(CardSaveOperationBody *menu) {
    void (*next_callback)(CardSaveOperationBody *menu);
    ObjectNodeHeader *object_base;
    s32 entry_index;
    s32 entry_active;

    entry_index = menu->entry_index;
    entry_active = card_slot_header_cache[entry_index].marker;
    object_base = NODE_HEADER(menu);
    if (entry_active != 0) {
        next_callback = card_dev_update_copy_destination_selection;
        menu->saved_entry_index = entry_index;
    } else {
        menu->completion_callback = card_dev_handle_load_and_manage_input;
        card_dev_show_no_saved_game_notice(object_base);
        next_callback = card_dev_poll_status_and_dismiss_dialog;
    }
    (NODE_HEADER(menu))->update_callback = next_callback;
}
