#include "common.h"

#include "frontend/card/message.h"
#include "frontend/card.h"
#include "frontend/libcard/message_dialog.h"

/* Open message 13 for the owner and wait for a button. */
void card_dev_show_format_success_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 0xd, CARD_DIALOG_NOTICE, NULL);
}
