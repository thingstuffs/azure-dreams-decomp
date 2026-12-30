#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"
#include "frontend/libcard/message_dialog.h"

/* Open message 3 for the owner and wait for a button. */
void card_dev_show_damaged_memory_card_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 3, CARD_DIALOG_NOTICE, NULL);
}
