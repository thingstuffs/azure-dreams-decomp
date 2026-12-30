#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Show message 6 for the owner until *progress_dialog_active becomes zero. */
void card_boot_show_saving_progress(ObjectNodeHeader *owner, s32 *progress_dialog_active) {
    card_boot_create_or_reset_message_dialog(owner, 6, CARD_DIALOG_PROGRESS, progress_dialog_active);
}
