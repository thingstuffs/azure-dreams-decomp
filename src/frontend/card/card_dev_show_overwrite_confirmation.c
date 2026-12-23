#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Open question 5 for the owner; the answer goes to result_slot. */
void card_dev_show_overwrite_confirmation(struct ObjectNodeHeader *owner, s32 *result_slot) {
    init_card_message_object(owner, 5, 1, result_slot);
}
