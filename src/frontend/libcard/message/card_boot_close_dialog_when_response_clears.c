#include "frontend/libcard/message_callbacks_api.h"
#include "common.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard/message_dialog.h"

/* Closes the dialog once *result is zero. */
void card_boot_close_dialog_when_response_clears(CardMessageDialogBody *dialog) {
    if (*dialog->result == CARD_WAIT_RELEASE) {
        card_boot_close_message_dialog(0);
    }
}
