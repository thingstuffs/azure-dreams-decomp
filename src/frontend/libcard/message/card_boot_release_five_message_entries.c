#include "common.h"
#include "frontend/libcard/message.h"
#include "slus.h"

/* Release the text of the dialog's first five display entries. */
void card_boot_release_five_message_entries(CardMessageDialogBody *dialog) {
    s32 entry_index;

    for (entry_index = 0; entry_index < 5; entry_index++) {
        noop_release_notification(dialog->entries[entry_index]->draw_commands);
    }
}
