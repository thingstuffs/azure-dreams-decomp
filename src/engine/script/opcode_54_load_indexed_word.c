#include "common.h"

#include "engine/script.h"
#include "engine/message.h"

/* Opcode 0x36: Load word: v[var] = LE32(addr32 + 4 * u8). */
void script_load_table_word_a(MessageWindow *window) {
    u8 *operand_ptr;
    u8 *address_bytes;
    u8 dst_index;
    u8 src_index;
    u32 src_offset;
    u32 base_address;

    operand_ptr = window->cursor;
    dst_index = operand_ptr[0];
    operand_ptr = operand_ptr + 1;
    window->cursor = operand_ptr;
    src_index = operand_ptr[0];
    address_bytes = operand_ptr + 1;
    window->cursor = address_bytes;
    src_offset = (u32)src_index << 2;

    base_address = (u32)operand_ptr[1] + ((u32)address_bytes[1] << 8)
    + ((u32)address_bytes[2] << 16) + ((u32)address_bytes[3] << 24);
    window->cursor = operand_ptr + 5;
    {
        ScriptController *controller = window->controller;
        u8 *src_bytes;

        controller->variables[dst_index] = *(u8 *)(base_address + src_offset);
        src_bytes = (u8 *)(base_address + src_offset);
        controller->variables[dst_index] += (u32)src_bytes[1] << 8;
        controller->variables[dst_index] += (u32)src_bytes[2] << 16;
        controller->variables[dst_index] += (u32)src_bytes[3] << 24;
    }
}
