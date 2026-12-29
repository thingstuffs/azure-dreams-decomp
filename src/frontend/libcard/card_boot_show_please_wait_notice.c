#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Show message 2 for the owner until *result becomes zero. */
void card_boot_show_please_wait_notice(ObjectNodeHeader *owner, s32 *result) {
    card_boot_create_or_reset_message_dialog(owner, 2, CARD_DIALOG_PROGRESS, result);
}
