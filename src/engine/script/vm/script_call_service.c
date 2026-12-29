#include "engine/message.h"
#include "engine/script/vm.h"

/* Opcode 0x2E calls the numbered service with variables 0 through 3. */
void script_call_service(MessageWindow *window) {
    u8 *cursor = window->cursor;
    ScriptController *controller = window->controller;
    u8 index = *cursor;
    ScriptNative *handlers = controller->service_handlers;

    window->cursor = cursor + 1;
    controller->script_data.variables[SCRIPT_RESULT_SLOT] = handlers[index](
        controller->script_data.variables[0], controller->script_data.variables[1],
        controller->script_data.variables[2], controller->script_data.variables[3]);
}
