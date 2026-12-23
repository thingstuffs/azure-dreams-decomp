#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Open message 1 for the owner and wait for a button. */
void card_dev_show_no_memory_card_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 1, 0, 0);
}
