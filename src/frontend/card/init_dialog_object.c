#include "frontend/card/message_display.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Process the embedded data at offset 0x24, then the containing object. */
void init_dialog_object(CardDevDialogDisplay *dialog) {
    initialize_four_paired_drawing_records(dialog->command_buffer, dialog);
    position_linked_dialog_and_bind_object_data(dialog);
}
