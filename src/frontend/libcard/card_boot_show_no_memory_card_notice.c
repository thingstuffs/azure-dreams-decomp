#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Open message 1 for the owner and wait for a button. */
void card_boot_show_no_memory_card_notice(ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 1, CARD_DIALOG_NOTICE, NULL);
}
