#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Open message 12 for the owner and wait for a button. */
void card_dev_show_format_failure_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 0xc, 0, 0);
}
