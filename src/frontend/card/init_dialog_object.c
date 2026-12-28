#include "frontend/card/message_display.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Build the dialog's frame primitives, then centre its fifth entry on screen and have it draw them. */
void init_dialog_object(CardDevDialogDisplay *dialog) {
    init_frame_primitive_pairs(&dialog->command_buffer->color, dialog);
    center_card_dialog_frame(dialog);
}
