#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Forwards the owner to init_card_message_object with fixed arguments 0x11, 0, and 0. */
void card_dev_show_overwrite_protected_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 0x11, 0, 0);
}
