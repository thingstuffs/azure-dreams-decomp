#include "common.h"
#include "engine/text.h"
#include "sdk/libc.h"

/* Writes a two-byte character code to a slot, terminates it if needed, and returns the slot. */
char *write_char_pair(char *buffer, char *code, s32 slot_index) {
    s32 needs_terminator;
    char *slot;

    needs_terminator = fill_string_tail_and_detect_zero(buffer, slot_index);
    slot = buffer + slot_index * TEXT_CELL_BYTES;
    strncpy(slot, code, TEXT_CELL_BYTES);
    if (needs_terminator != 0) {
        slot[TEXT_CELL_BYTES] = 0;
    }
    return slot;
}
