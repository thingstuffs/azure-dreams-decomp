#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Passes owner to card_boot_create_or_reset_message_dialog with 0x11 and two zero arguments. */
void card_boot_show_overwrite_protected_notice(ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 0x11, 0, NULL);
}
