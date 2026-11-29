#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "frontend/libcard/message.h"

extern CardMessageDialogBody D_80028808;

// Optionally flags the linked record, processes the global record, and sets status bits.
s32 card_boot_close_message_dialog(s32 flagLinkedRecord) {
    CardMessageDialogBody *record = &D_80028808;
    if (flagLinkedRecord != 0) {
        record->owner->flags |= 0x2000;
    }
    card_boot_release_five_message_entries(record);
    NODE_HEADER(record)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    return D_80028808.selected_choice;
}
