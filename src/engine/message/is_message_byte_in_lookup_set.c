#include "common.h"
#include "slus.h"
#include "slus/data.h"

/* Returns whether value matches any of the nine listed bytes. */
s32 is_message_byte_in_lookup_set(s8 value) {
    s8 byte_table[9] = { 10, -3, -2, -1, 0, 75, 21, 22, 23 };
    s32 byte_index;

    for (byte_index = 0; byte_index < 9; byte_index++) {
        if (value == byte_table[byte_index]) {
            return 1;
        }
    }
    return 0;
}
