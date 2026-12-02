#include "common.h"

#include "slus.h"

typedef struct {
    u32 word0;
    u32 word1;
    u8 byte8;
} __attribute__((packed)) Func80038C40Data;

extern Func80038C40Data message_advance_lookup_bytes;

/* Returns whether value matches any of the nine bytes in message_advance_lookup_bytes. */
s32 is_message_byte_in_lookup_set(s8 value) {
    Func80038C40Data byte_table;
    s32 byte_index;

    byte_table = message_advance_lookup_bytes;
    for (byte_index = 0; byte_index < 9; byte_index++) {
        if (value == ((s8 *)&byte_table)[byte_index]) {
            return 1;
        }
    }
    return 0;
}
