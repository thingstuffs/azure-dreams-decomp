#include "common.h"
#include "frontend/libcard/interfaces.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Open message 9 for the owner and wait for a button. */
void card_boot_show_no_space_overwrite_notice(ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 9, CARD_DIALOG_NOTICE, NULL);
}
