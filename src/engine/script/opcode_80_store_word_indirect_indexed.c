#include "common.h"
#include "engine/script.h"
#include "engine/script/vm.h"


/* Opcode 0x50: Store variable v[source] through entry [v[index]] of the pointer table at the inline address.
 * Only the first byte of that entry is read as the store address, unlike the load opcode 0x4F which assembles
 * all four; no shipped script uses this opcode. */
void script_store_indirect_by_variable(MessageWindow *window) {
    u8 *read_ptr;
    u8 *addr_bytes;
    ScriptController *table;
    u32 source_slot;
    u32 lookup_addr;
    u32 index_slot;
    u32 element_offset;
    u32 addr_byte_1;
    u32 addr_byte_2;
    u32 addr_byte_3;
    u8 *entry;
    s32 *destination;

    read_ptr = window->cursor;
    source_slot = read_ptr[0];
    read_ptr++;
    window->cursor = read_ptr;
    index_slot = read_ptr[0];
    table = window->controller;
    element_offset = table->variables[index_slot];
    addr_bytes = read_ptr + 1;
    window->cursor = addr_bytes;
    lookup_addr = read_ptr[1];
    read_ptr += 5;
    source_slot <<= 2;
    addr_byte_1 = addr_bytes[1];
    addr_byte_2 = addr_bytes[2];
    addr_byte_3 = addr_bytes[3];
    source_slot += (u32)table;
    window->cursor = read_ptr;
    /* BYTES: without the loop that runs once, two of the values end up in swapped registers and do not match. */
    do {
        element_offset <<= 2;
    } while (0);
    addr_byte_1 <<= 8;
    lookup_addr += addr_byte_1;
    addr_byte_2 <<= 16;
    lookup_addr += addr_byte_2;
    addr_byte_3 <<= 24;
    lookup_addr += addr_byte_3;
    lookup_addr += element_offset;
    entry = script_address_from_word(lookup_addr);
    destination = script_address_from_word(*entry);
    *destination = *(s32 *)(source_slot + 0x48);
}
