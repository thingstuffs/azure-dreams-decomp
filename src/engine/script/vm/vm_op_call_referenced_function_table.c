#include "common.h"

#include "engine/script/vm.h"
#include "engine/message.h"

/* Opcode 0x2F: Call entry u8 of the handler table whose pointer is stored at the 32-bit address, with v0..v3; result to v15. */
void script_call_service_from_table(MessageWindow *window) {
    u8 *read_ptr = window->cursor;
    ScriptController *controller = window->controller;
    u8 handler_index = *read_ptr++;
    u8 *table_ref;
    ScriptNative *handlers;

    window->cursor = read_ptr;
    table_ref = (u8 *)(read_ptr[0] + (read_ptr[1] << 8) +
                       (read_ptr[2] << 16) + (read_ptr[3] << 24));
    read_ptr += 4;
    handlers = (ScriptNative *)(table_ref[0] + (table_ref[1] << 8) +
                                       (table_ref[2] << 16) + (table_ref[3] << 24));
    window->cursor = read_ptr;
    controller->variables[15] = handlers[handler_index](controller->variables[0], controller->variables[1],
                                            controller->variables[2], controller->variables[3]);
}
