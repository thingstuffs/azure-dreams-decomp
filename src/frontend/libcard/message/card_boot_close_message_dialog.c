#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "frontend/libcard/message.h"


// Optionally flags the linked record, processes the global record, and sets status bits.
s32 card_boot_close_message_dialog(s32 flagLinkedRecord) {
    CardMessageDialogBody *record = &card_boot_message_dialog_body;
    if (flagLinkedRecord != 0) {
        record->owner->flags |= NODE_TASK_DONE;
    }
    card_boot_release_five_message_entries(record);
    NODE_MARK_REMOVE(record);
    return card_boot_message_dialog_body.selected_choice;
}
