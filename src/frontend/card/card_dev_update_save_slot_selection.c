#include "common.h"
#include "frontend/card/save_operation.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/save.h"
#include "main/data.h"


/* Refresh the slot selection, recheck the card and resume load and management input. */
void card_dev_update_save_slot_selection(CardSaveOperationBody *menu) {
    card_devkit_refresh_save_slot_selection(menu);
    card_dev_recheck_selected_channel();
    NODE_HEADER(menu)->update_callback = card_dev_handle_load_and_manage_input;
}
