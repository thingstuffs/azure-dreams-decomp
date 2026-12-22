#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard/resource.h"
#include "frontend/libcard.h"

/* Passes owner, 11, and two zero arguments to card_boot_create_or_reset_message_dialog. */
void card_boot_show_load_failure_notice(struct ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 0xb, 0, NULL);
}
