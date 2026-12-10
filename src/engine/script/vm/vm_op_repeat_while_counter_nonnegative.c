#include "common.h"
#include "engine/script/vm.h"
#include "engine/message.h"

/* Opcode 0x55: Repeat this opcode while the decremented loop counter is >= 0 (waits counter + 1 frames). */
void script_wait_loop_counter(MessageWindow *window) {
    u8 loop_count = window->loop_counter;

    loop_count--;
    window->loop_counter = loop_count;
    if ((s8)loop_count >= 0) {
        window->message_handler = 0;
        window->cursor--;
    }
}
