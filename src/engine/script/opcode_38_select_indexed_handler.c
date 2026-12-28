#include "common.h"

#include "engine/message.h"
#include "engine/script.h"

/* Opcode 0x26: Call handler u8 of the resident handler table, then resume the message window. */
void script_call_indexed_handler(MessageWindow *window) {
    window->service_index = *window->cursor++;
    window->message_handler = run_script_callback_and_resume_message;
}
