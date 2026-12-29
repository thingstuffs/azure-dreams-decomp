#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Open message 17 for the owner and wait for a button. */
void card_boot_show_overwrite_protected_notice(ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 0x11, CARD_DIALOG_NOTICE, NULL);
}
