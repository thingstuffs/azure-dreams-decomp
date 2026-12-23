#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Show message 2 for the owner until *result_slot becomes zero. */
void card_dev_show_please_wait_notice(struct ObjectNodeHeader *owner, s32 *result_slot) {
    init_card_message_object(owner, 2, 2, result_slot);
}
