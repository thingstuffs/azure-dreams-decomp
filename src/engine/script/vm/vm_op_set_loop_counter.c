#include "common.h"
#include "engine/script/vm.h"
#include "engine/message.h"

/* Opcode 0x54: Set the loop counter (+0x88) to u8. */
void script_set_loop_counter(MessageWindow *window)
{
    u8 *input = window->cursor;
    u8 loop_counter = *input;

    window->cursor = input + 1;
    window->loop_counter = loop_counter;
}
