#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Forwards owner to init_card_message_object with fixed arguments 3, 0, and 0. */
void card_dev_show_damaged_memory_card_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 3, 0, 0);
}
