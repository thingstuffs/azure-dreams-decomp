#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Show message 14 for the parent until *result becomes zero. */
void card_boot_show_loading_progress(ObjectNodeHeader *parent, s32 *result) {
    card_boot_create_or_reset_message_dialog(parent, 0xe, CARD_DIALOG_PROGRESS, result);
}
