#include "common.h"
#include "engine/script.h"

#include "engine/script/vm.h"

/* Opcode 0x47: Load word: v[var] = LE32(addr32 + 4 * v[index]). */
void script_load_table_word_by_variable(MessageWindow *window) {
    u8 *operands;
    u8 *address_bytes;
    u8 *entry;
    ScriptController *controller;
    u32 dst_index;
    u32 src_index;
    u32 table_offset;
    u32 address_byte_2;
    u32 table_word;

    operands = window->cursor;
    dst_index = operands[0];
    controller = window->controller;
    operands++;
    window->cursor = operands;
    src_index = operands[0];
    address_bytes = operands + 1;
    window->cursor = address_bytes;

    table_offset = controller->script_data.variables[src_index];
    address_byte_2 = address_bytes[2];
    table_offset <<= 2;
    entry = (u8 *)(operands[1] + (address_bytes[1] << 8) +
                   (address_byte_2 << 16) + ((u32)address_bytes[3] << 24) +
                   table_offset);
    window->cursor = operands + 5;

    table_word = entry[0];
    controller->script_data.variables[dst_index] = table_word;
    table_word += entry[1] << 8;
    controller->script_data.variables[dst_index] = table_word;
    table_word += entry[2] << 16;
    controller->script_data.variables[dst_index] = table_word;
    table_word += (u32)entry[3] << 24;
    controller->script_data.variables[dst_index] = table_word;
}
