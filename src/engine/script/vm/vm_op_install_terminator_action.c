#include "engine/message.h"
#include "engine/script/vm.h"

/* Opcode 0x57 breaks the page. In an active window the next byte selects whether to leave the CD alone, fade it or
 * stop it and wait for idle before the countdown. */
void script_page_break(MessageWindow *window) {
    window->message_handler = noop_script_terminator_action;
    window->cursor--;
}
