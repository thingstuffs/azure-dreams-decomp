#include "common.h"

#include "engine/script.h"
#include "engine/message.h"
#include "engine/script/vm.h"

/* Opcode 0x46: Load word: v[var] = LE32(addr32 + 4 * u8) (same as opcode 0x36). */
void script_load_table_word_b(MessageWindow *window) {
    ScriptController *controller;
    u8 *src_bytes;
    u8 *cursor;
    u8 *address_bytes;
    u8 dst_index;
    u32 src_offset;
    u32 base_address;
    u8 *table;

    cursor = window->cursor;
    dst_index = *cursor++;
    window->cursor = cursor;
    src_offset = cursor[0] << 2;
    address_bytes = cursor + 1;
    window->cursor = address_bytes;

    base_address = address_bytes[0] + (address_bytes[1] << 8)
        + (address_bytes[2] << 16) + ((u32)address_bytes[3] << 24);
    window->cursor = address_bytes + 4;
    controller = window->controller;

    table = script_address_from_word(base_address);
    controller->script_data.variables[dst_index] = table[src_offset];
    src_bytes = &table[src_offset];
    controller->script_data.variables[dst_index] += src_bytes[1] << 8;
    controller->script_data.variables[dst_index] += src_bytes[2] << 16;
    controller->script_data.variables[dst_index] += (u32)src_bytes[3] << 24;
}
