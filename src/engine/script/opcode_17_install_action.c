#include "common.h"
#include "m2c_compat.h"

#include "engine/script.h"
#include "engine/message/state.h"

/* Opcode 0x11: Wait for a button press. */
void script_wait_button(MessageWindow *window) {
    window->message_handler = &wait_for_message_flag;
}
