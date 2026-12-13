#include "common.h"
#include "slus.h"
#include "slus/data.h"

/* Returns whether value matches any of the nine bytes in message_advance_lookup_bytes. */
s32 is_message_byte_in_lookup_set(s8 value) {
    MessageAdvanceBytes byte_table;
    s32 byte_index;

    byte_table = message_advance_lookup_bytes;
    for (byte_index = 0; byte_index < 9; byte_index++) {
        if (value == byte_table.bytes[byte_index]) {
            return 1;
        }
    }
    return 0;
}
