#include "engine/message.h"

/* Run the selected handler and advance the state callback on a nonzero result. */
void run_message_opcode_handler(MessageWindow *window) {
    ScriptController *controller = window->controller;
    s32 result;

    result = controller->service_handlers[window->service_index](
        controller->script_data.variables[0], controller->script_data.variables[1],
        controller->script_data.variables[2], controller->script_data.variables[3]);
    controller->script_data.variables[SCRIPT_RESULT_SLOT] = result;
    if (result != 0) {
        window->last_service_result = result;
        window->message_handler = update_message_window;
    }
}
