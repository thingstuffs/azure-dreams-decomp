#include "common.h"
#include "engine/script/vm.h"
#include "engine/message.h"

/* Opcode 0x55: Repeat this opcode while the decremented loop counter is >= 0; after opcode 0x54 n the script waits n
 * frames (n up to 128). */
void script_wait_loop_counter(MessageWindow *window) {
    u8 loop_count = --window->loop_counter;
    if ((s8)loop_count >= 0) {
        window->message_handler = NULL;
        window->cursor--;
    }
}
