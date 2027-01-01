#include "engine/message.h"
#include "engine/script.h"

/* Opcode 0x12 starts a frame countdown from its 16-bit operand. Holding Circle ends it early when skipping is enabled. */
void script_wait_frames(MessageWindow *window) {
    u8 *cursor = window->cursor;

    window->countdown = cursor[0] + (cursor[1] << 8);
    window->cursor += 2;
    window->message_handler = wait_message_countdown;
}
