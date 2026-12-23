#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Open message 10 for the owner and wait for a button. */
void card_dev_show_insufficient_space_card_advice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 0xa, 0, 0);
}
