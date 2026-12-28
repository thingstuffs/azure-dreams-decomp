#include "common.h"
#include "frontend/card.h"
#include "frontend/card/message_display.h"
#include "frontend/card/server_imports.h"

/* Release the draw handle in each of the four text entries. */
void card_dev_release_dialog_texts(CardDevDialogDisplay *dialog) {
    s32 index;

    for (index = 0; index < 4; index++) {
        func_80051FBC(dialog->entries[index]->draw_commands);
    }
}
