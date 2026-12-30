#include "engine/message.h"
#include "engine/message/data.h"
#include "engine/script/vm.h"
#include "engine/town.h"
#include "engine/script/opcodes.h"

/* Processes stream control bytes until the next data byte. */
void process_message_control_bytes(MessageWindow *window) {
    ScriptController *controller;
    s8 signed_opcode;
    u8 opcode;
    u8 *command_ptr;
    u8 *operand_ptr;
    u8 *variable_command;
    u8 **text;

    opcode = *window->cursor;
    controller = window->controller;
    while ((u8)(opcode + 3) < 3U || opcode == MESSAGE_TEXT_RETURN) {
        command_ptr = window->cursor;
        signed_opcode = *command_ptr;
        if (signed_opcode == MESSAGE_SHOW_VARIABLE) {
            *window->returns.next = command_ptr + 2;
            variable_command = window->cursor;
            window->returns.next++;
            window->cursor = variable_command + 1;
            format_fullwidth_decimal(controller->script_data.variables[variable_command[1]],
                                     window->controller->decimal_text);
            window->cursor = window->controller->decimal_text;
        } else if (signed_opcode == MESSAGE_SHOW_STRING) {
            *window->returns.next = command_ptr + 2;
            command_ptr = window->cursor;
            window->returns.next++;
            window->cursor = command_ptr + 1;
            window->cursor = message_control_string_table[command_ptr[1]];
        } else if (signed_opcode == MESSAGE_SHOW_TEXT_AT) {
            *window->returns.next = command_ptr + 5;
            command_ptr = window->cursor;
            operand_ptr = command_ptr + 1;
            window->returns.next++;
            window->cursor = operand_ptr;
            text = read_script_address(operand_ptr);
            window->cursor = *text;
        } else {
            script_return(window);
        }
        opcode = *window->cursor;
    }
}
