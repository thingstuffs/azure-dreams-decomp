#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Forward the owner and value to card_boot_create_or_reset_message_dialog with fixed parameters 6 and 2. */
void card_boot_show_saving_progress(ObjectNodeHeader *owner, s32 *result) {
    card_boot_create_or_reset_message_dialog(owner, 6, 2, result);
}
