#include "common.h"

#include "engine/script/vm.h"
#include "engine/message.h"

/* Opcode 0x4C: Call the native function at the 32-bit address with v0..v3; the result goes to v15. */
void script_call_native(MessageWindow *window) {
    u8 *cursor = window->cursor;
    ScriptController *controller = window->controller;
    ScriptNative handler = (ScriptNative)read_script_address(cursor);

    window->cursor = cursor + 4;
    controller->variables[15] = handler(controller->variables[0], controller->variables[1], controller->variables[2], controller->variables[3]);
}
