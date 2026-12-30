#include "common.h"

#include "engine/script/vm.h"
#include "engine/message.h"

/* Opcode 0x4C: Call the native function at the 32-bit address with v0..v3; the result goes to v15. */
void script_call_native(MessageWindow *window) {
    ScriptController *controller = window->controller;
    ScriptNative handler = read_script_address(window->cursor);

    window->cursor += 4;
    controller->script_data.variables[SCRIPT_RESULT_SLOT] =
        handler(controller->script_data.variables[0], controller->script_data.variables[1],
                controller->script_data.variables[2], controller->script_data.variables[3]);
}
