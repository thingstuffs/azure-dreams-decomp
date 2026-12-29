#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Open message 7 for the owner and wait for a button. */
void card_boot_show_no_saved_game_notice(ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 7, CARD_DIALOG_NOTICE, NULL);
}
