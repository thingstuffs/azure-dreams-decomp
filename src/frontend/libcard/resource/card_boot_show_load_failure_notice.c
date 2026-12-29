#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard/resource.h"
#include "frontend/libcard.h"

/* Open message 11 for the owner and wait for a button. */
void card_boot_show_load_failure_notice(struct ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 0xb, CARD_DIALOG_NOTICE, NULL);
}
