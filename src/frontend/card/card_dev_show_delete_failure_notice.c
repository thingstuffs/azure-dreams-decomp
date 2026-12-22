#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Pass the target to init_card_message_object with code 0x13 and zero options. */
void card_dev_show_delete_failure_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 0x13, 0, 0);
}
