#include "engine/message.h"
#include "engine/script.h"

/* Opcode 0x12: Wait the number of frames given by the 16-bit operand. */
void script_wait_frames(MessageWindow *window) {
    u8 *cursor = window->cursor;

    window->countdown = cursor[0] + (cursor[1] << 8);
    window->cursor += 2;
    window->message_handler = wait_message_countdown;
}
