#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Open message 3 for the owner and wait for a button. */
void card_boot_show_damaged_memory_card_notice(ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 3, CARD_DIALOG_NOTICE, NULL);
}
