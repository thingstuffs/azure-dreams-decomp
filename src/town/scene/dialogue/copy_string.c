#include "common.h"
#include "town/scene/dialogue.h"

/* Copy a zero-terminated string and return the destination. */
u8 *copy_string(u8 *destination, const char *source) {
    u8 *destination_start;
    u8 *write_ptr;
    const char *read_ptr;

    write_ptr = destination;
    read_ptr = source;
    destination_start = write_ptr;
    if (*read_ptr != 0) {
        do {
            *write_ptr = *read_ptr;
            read_ptr += 1;
            write_ptr += 1;
        } while (*read_ptr != 0);
    }
    *write_ptr = 0;
    return destination_start;
}
