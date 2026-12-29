#include "engine/message.h"
#include "engine/script.h"

/* Opcode 0x27: Poll handler [group][entry] (two u8) until it returns nonzero. */
void script_poll_group_handler(MessageWindow *window) {
    u8 *cursor = window->cursor;
    u8 service_index = *cursor++;
    u8 service_entry;

    window->cursor = cursor;
    window->service_index = service_index;
    service_entry = *cursor++;
    window->cursor = cursor;
    window->message_handler = run_message_table_handler;
    window->service_entry = service_entry;
}
