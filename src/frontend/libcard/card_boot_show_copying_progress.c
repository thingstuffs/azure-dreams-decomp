#include "common.h"
#include "frontend/libcard/interfaces.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Show message 15 for the owner until *progress_dialog_active becomes zero. */
void card_boot_show_copying_progress(ObjectNodeHeader *owner, s32 *progress_dialog_active) {
    card_boot_create_or_reset_message_dialog(owner, 0xf, CARD_DIALOG_PROGRESS, progress_dialog_active);
}
