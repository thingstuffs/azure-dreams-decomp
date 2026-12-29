#include "common.h"
#include "engine/message.h"
#include "engine/script.h"

/* Opcode 0x13: Wait until the event flag given by the 16-bit operand is set. */
void script_wait_flag_set(MessageWindow *window) {
    u8 *cursor = window->cursor;

    window->wait_flag = cursor[0] + (cursor[1] << 8);
    window->cursor += 2;
    window->message_handler = wait_message_resident_bit;
}
