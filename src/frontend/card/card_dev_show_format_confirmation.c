#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"
#include "frontend/libcard/message_dialog.h"

/* Open question 0 for the owner; the answer goes to answer_slot. */
void card_dev_show_format_confirmation(struct ObjectNodeHeader *owner, s32 *answer_slot) {
    init_card_message_object(owner, 0, CARD_DIALOG_CONFIRM, answer_slot);
}
