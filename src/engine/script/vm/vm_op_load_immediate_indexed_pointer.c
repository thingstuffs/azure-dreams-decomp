#include "common.h"
#include "engine/script.h"

#include "engine/script/vm.h"

/* Opcode 0x4D: Load through a pointer table: v[var] = *LE32(addr32 + 4 * u8). */
void script_load_indirect(MessageWindow *window) {
    u8 *table_entry;
    u8 *address_bytes;
    u8 *cursor;
    u8 dst_index;
    u32 table_offset;
    u32 table_addr;
    s32 *source;

    cursor = window->cursor;
    dst_index = cursor[0];
    cursor = cursor + 1;
    window->cursor = cursor;
    table_offset = cursor[0];
    address_bytes = cursor + 1;
    window->cursor = address_bytes;
    table_offset <<= 2;

    table_addr = cursor[1] + (address_bytes[1] << 8)
    + (address_bytes[2] << 16) + ((u32)address_bytes[3] << 24);
    window->cursor = cursor + 5;
    table_entry = script_address_from_word(table_addr + table_offset);

    source = read_script_address(table_entry);
    window->controller->script_data.variables[dst_index] = *source;
}
