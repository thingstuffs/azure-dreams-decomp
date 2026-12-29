#include "common.h"
#include "engine/script.h"
#include "engine/script/vm.h"

/* Opcode 0x3A: Store word: LE32(addr32 + 4 * u8) = v[var]. */
void script_store_table_word(MessageWindow *window) {
    u8 *dst;
    ScriptController *controller;
    u8 *addr_bytes;
    u8 *cursor;
    u32 src_index;
    u32 dst_offset;
    u32 addr_byte0;
    u32 addr_byte1;
    u32 addr_byte2;
    u32 addr_byte3;

    cursor = window->cursor;
    src_index = *cursor;
    cursor++;
    window->cursor = cursor;
    dst_offset = *cursor;
    addr_bytes = (cursor + 1);
    window->cursor = addr_bytes;

    addr_byte0 = cursor[1];
    addr_byte1 = addr_bytes[1];
    addr_byte2 = addr_bytes[2];
    addr_byte3 = addr_bytes[3];
    window->cursor = (cursor + 5);

    dst_offset *= 4;
    dst = (u8 *)(addr_byte0 + (addr_byte1 << 8) +
                 (addr_byte2 << 16) + (addr_byte3 << 24) +
                 dst_offset);
    controller = window->controller;

    dst[0] = controller->script_data.variables[src_index];
    dst[1] = controller->script_data.variables[src_index] >> 8;
    dst[2] = controller->script_data.variables[src_index] >> 16;
    dst[3] = controller->script_data.variables[src_index] >> 24;
}
