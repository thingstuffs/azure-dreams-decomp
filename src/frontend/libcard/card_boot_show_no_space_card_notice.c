#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Calls card_boot_create_or_reset_message_dialog with the supplied owner, 10, and two zero arguments. */
void card_boot_show_no_space_card_notice(ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 0xa, 0, NULL);
}
