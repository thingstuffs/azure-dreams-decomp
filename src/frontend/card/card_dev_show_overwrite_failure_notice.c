#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"
#include "frontend/libcard/message_dialog.h"

/* Open message 8 for the owner and wait for a button. */
void card_dev_show_overwrite_failure_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 8, CARD_DIALOG_NOTICE, NULL);
}
