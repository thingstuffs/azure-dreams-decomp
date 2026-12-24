#include "engine/message.h"
#include "engine/script.h"

/* Opcode 0x12: Wait the number of frames given by the 16-bit operand. */
void script_wait_frames(MessageWindow *window) {
    u32 addr_or_high = (u32)window->cursor;
    u8 *cursor = window->cursor;
    u32 low_byte = cursor[0];

    /* BYTES: Reading both bytes through the cursor leaves out the second copy of the address. */
    addr_or_high = *(u8 *)(addr_or_high + 1);
    window->cursor = cursor + 2;
    window->message_handler = wait_message_countdown;
    window->countdown = low_byte + (addr_or_high << 8);
}
