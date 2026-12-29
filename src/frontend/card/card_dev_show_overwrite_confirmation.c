#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"
#include "frontend/libcard/message_dialog.h"

/* Open question 5 for the owner; the answer goes to result_slot. */
void card_dev_show_overwrite_confirmation(struct ObjectNodeHeader *owner, s32 *result_slot) {
    init_card_message_object(owner, 5, CARD_DIALOG_CONFIRM, result_slot);
}
