#include "common.h"
#include "town/shop.h"

/* Clears length bytes in the buffer and returns the buffer. */
u8 *clear_bytes(void *data, s32 length) {
    u8 *buffer = data;
    s32 index;

    index = 0;
    if (length > 0) {
        do {
            *(buffer + index) = 0;
            index += 1;
        } while (index < length);
    }
    return buffer;
}
