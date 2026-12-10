#include "common.h"
#include "engine/message.h"
#include "engine/script.h"

/* Opcode 0x13: Wait until the event flag given by the 16-bit operand is set. */
void script_wait_flag_set(MessageWindow *window) {
    u32 addr_or_high = (u32)window->cursor;
    u32 start_addr = addr_or_high;
    u32 low_byte = *(u8 *)addr_or_high;

    addr_or_high = *(u8 *)(addr_or_high + 1);
    window->cursor = (u8 *)(start_addr + 2);
    window->message_handler = wait_message_resident_bit;
    window->wait_flag = (u16)(low_byte + (addr_or_high << 8));
}
