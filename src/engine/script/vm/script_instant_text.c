#include "engine/message.h"
#include "engine/script/vm.h"

/* Opcode 0x0B enables instant text until the renderer stops at a line wrap or a byte that ends this run. */
void script_instant_text(MessageWindow *window) {
    window->text_advance_mode = MESSAGE_TEXT_INSTANT;
}
