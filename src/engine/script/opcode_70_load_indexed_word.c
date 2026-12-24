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
    u8 src_index;
    u32 src_offset;
    u32 base_address;
    u8 *table;

    cursor = window->cursor;
    dst_index = cursor[0];
    cursor = cursor + 1;
    window->cursor = cursor;
    src_index = cursor[0];
    address_bytes = cursor + 1;
    window->cursor = address_bytes;
    src_offset = src_index << 2;

    base_address = cursor[1] + (address_bytes[1] << 8)
    + (address_bytes[2] << 16) + ((u32)address_bytes[3] << 24);
    window->cursor = cursor + 5;
    controller = window->controller;

    table = script_address_from_word(base_address);
    controller->variables[dst_index] = table[src_offset];
    src_bytes = &table[src_offset];
    controller->variables[dst_index] += src_bytes[1] << 8;
    controller->variables[dst_index] += src_bytes[2] << 16;
    controller->variables[dst_index] += (u32)src_bytes[3] << 24;
}
