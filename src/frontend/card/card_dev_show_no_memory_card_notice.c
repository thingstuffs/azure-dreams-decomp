#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Forwards owner to init_card_message_object with fixed options (1, 0, 0). */
void card_dev_show_no_memory_card_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 1, 0, 0);
}
