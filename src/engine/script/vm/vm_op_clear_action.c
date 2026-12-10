#include "common.h"
#include "m2c_compat.h"

#include "engine/script/vm.h"
#include "engine/message.h"

/* Opcode 0x30: Yield until the next frame. */
void script_yield(MessageWindow *window) {
    window->message_handler = 0;
}
