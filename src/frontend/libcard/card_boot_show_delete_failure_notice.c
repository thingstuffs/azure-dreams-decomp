#include "common.h"

#include "frontend/libcard/card_boot_create_or_reset_message_dialog_api.h"
#include "frontend/libcard.h"

/* Dispatches command 0x13 with the supplied argument and two zero arguments. */
void card_boot_show_delete_failure_notice(ObjectNodeHeader *command_arg) {
    card_boot_create_or_reset_message_dialog(command_arg, 0x13, 0, NULL);
}
