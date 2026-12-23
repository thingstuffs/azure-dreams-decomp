#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Open question 18 for the owner; the answer goes to result_slot. */
void card_dev_show_delete_confirmation(struct ObjectNodeHeader *owner, s32 *result_slot) {
    init_card_message_object(owner, 0x12, 1, result_slot);
}
