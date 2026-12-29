#include "common.h"
#include "frontend/libcard/interfaces.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Open question 5 for the owner; the answer goes to result. */
void card_boot_show_overwrite_confirmation(ObjectNodeHeader *owner, s32 *result) {
    card_boot_create_or_reset_message_dialog(owner, 5, CARD_DIALOG_CONFIRM, result);
}
