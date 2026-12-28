#include "engine/message.h"
#include "engine/script/vm.h"

/* Opcode 0x57: Page break: wait for the player in the way that the next byte picks. */
void script_page_break(MessageWindow *window) {
    window->message_handler = noop_script_terminator_action;
    window->cursor--;
}
