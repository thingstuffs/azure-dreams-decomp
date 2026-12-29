#include "common.h"
#include "frontend/libcard/message.h"
#include "slus.h"

/* Pass the texts of the dialog's first five entries to noop_release_notification, which does nothing. */
void card_boot_release_five_message_entries(CardMessageDialogBody *dialog) {
    s32 entry_index;

    for (entry_index = 0; entry_index < 5; entry_index++) {
        noop_release_notification(dialog->entries[entry_index]->draw_commands);
    }
}
