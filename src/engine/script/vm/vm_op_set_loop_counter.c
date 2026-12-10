#include "common.h"
#include "engine/script/vm.h"
#include "engine/message.h"

/* Opcode 0x54: Set the loop counter (+0x88) to u8. */
void script_set_loop_counter(MessageWindow *window)
{
    u8 *input = window->cursor;
    u8 current = *input;

    window->cursor = input + 1;
    window->loop_counter = current;
}
