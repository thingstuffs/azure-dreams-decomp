#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"

/* Invoke operation 0xb for the target with both options cleared. */
void card_dev_show_load_failure_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 0xb, 0, 0);
}
