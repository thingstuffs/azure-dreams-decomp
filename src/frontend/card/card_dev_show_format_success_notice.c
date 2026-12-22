#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Calls init_card_message_object with the owner and fixed arguments (13, 0, 0). */
void card_dev_show_format_success_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 0xd, 0, 0);
}
