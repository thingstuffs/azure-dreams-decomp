#include "common.h"
#include "frontend/card.h"
#include "frontend/card/message_display.h"
#include "frontend/card/server_imports.h"

/* Passes the draw commands of the four text entries to card_server_noop_release_notification. */
void card_dev_release_dialog_texts(CardDevDialogDisplay *dialog) {
    s32 index;

    for (index = 0; index < 4; index++) {
        card_server_noop_release_notification(dialog->entries[index]->draw_commands);
    }
}
