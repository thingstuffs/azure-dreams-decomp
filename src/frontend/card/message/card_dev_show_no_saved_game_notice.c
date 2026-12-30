#include "common.h"

#include "frontend/card/message.h"
#include "frontend/libcard/message_dialog.h"

/* Open message 7 for the owner and wait for a button. */
void card_dev_show_no_saved_game_notice(struct ObjectNodeHeader *owner) {
    init_card_message_object(owner, 7, CARD_DIALOG_NOTICE, NULL);
}
