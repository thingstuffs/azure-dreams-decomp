#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Starts mode 8 for the owner with no additional parameters. */
void card_boot_show_overwrite_failure_notice(ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 8, 0, 0);
}
