#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Forwards the owner to card_boot_create_or_reset_message_dialog with code 12 and two zero arguments. */
void card_boot_show_format_failure_notice(ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 0xc, 0, NULL);
}
