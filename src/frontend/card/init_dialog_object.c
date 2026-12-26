#include "frontend/card/message_display.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Process the embedded data at offset 0x24, then the containing object. */
void init_dialog_object(CardDevDialogDisplay *dialog) {
    init_frame_primitive_pairs(&dialog->command_buffer->color, dialog);
    center_view_on_object(dialog);
}
