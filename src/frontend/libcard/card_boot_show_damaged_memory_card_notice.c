#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Forwards the owner to card_boot_create_or_reset_message_dialog with mode 3 and zeroed trailing arguments. */
void card_boot_show_damaged_memory_card_notice(ObjectNodeHeader *owner) {
    card_boot_create_or_reset_message_dialog(owner, 3, 0, NULL);
}
