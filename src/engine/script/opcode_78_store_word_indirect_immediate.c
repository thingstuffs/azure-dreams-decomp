#include "common.h"
#include "engine/script.h"
#include "engine/script/vm.h"


/* Opcode 0x4E: Store variable v[source] through entry [index] of the pointer table at the inline address.
 * Only the first byte of that entry is read as the store address, unlike the load opcode 0x4D which assembles
 * all four; no shipped script uses this opcode. */
void script_store_indirect(MessageWindow *window) {
    u8 *cursor;
    u32 source_entry;
    u32 dest_offset;
    u32 dest_lookup;
    u8 *addr_bytes;
    u32 addr_byte1;
    u32 addr_byte2;
    u32 addr_byte3;
    ScriptController *controller;
    u8 *entry;
    s32 *destination;

    cursor = window->cursor;
    source_entry = cursor[0];
    cursor++;
    window->cursor = cursor;
    dest_offset = cursor[0];
    addr_bytes = cursor + 1;
    window->cursor = addr_bytes;
    dest_lookup = cursor[1];
    addr_byte1 = addr_bytes[1];
    addr_byte2 = addr_bytes[2];
    addr_byte3 = addr_bytes[3];
    window->cursor = cursor + 5;
    controller = window->controller;
    dest_offset <<= 2;
    addr_byte1 <<= 8;
    /* BYTES: without the loop that runs once, two of the values end up in swapped registers and do not match. */
    do {
        dest_lookup += addr_byte1;
    } while (0);
    addr_byte2 <<= 16;
    dest_lookup += addr_byte2;
    addr_byte3 <<= 24;
    dest_lookup += addr_byte3;
    dest_lookup += dest_offset;
    entry = script_address_from_word(dest_lookup);
    destination = script_address_from_word(*entry);
    *destination = controller->script_data.variables[source_entry];
}
