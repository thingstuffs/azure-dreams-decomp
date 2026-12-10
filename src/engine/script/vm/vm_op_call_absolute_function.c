#include "common.h"

#include "engine/script/vm.h"
#include "engine/message.h"

/* Opcode 0x4C: Call the native function at the 32-bit address with v0..v3; the result goes to v15. */
void script_call_native(MessageWindow *window) {
    register u8 *read_ptr = window->cursor;
    u32 addr_byte_0 = read_ptr[0];
    u32 addr_byte_1 = read_ptr[1];
    u32 addr_byte_2 = read_ptr[2];
    u32 addr_byte_3 = read_ptr[3];
    register ScriptNative handler;
    ScriptController *controller = window->controller;

    handler = (ScriptNative)(addr_byte_0 + (addr_byte_1 << 8) +
                                    (addr_byte_2 << 16) + (addr_byte_3 << 24));
    read_ptr += 4;
    window->cursor = read_ptr;
    controller->variables[15] = handler(controller->variables[0], controller->variables[1], controller->variables[2], controller->variables[3]);
}
