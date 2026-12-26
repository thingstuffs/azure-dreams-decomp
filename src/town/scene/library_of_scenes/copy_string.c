#include "common.h"
#include "town/scene/dialogue.h"

/* Copy a zero-terminated string and return the destination. */
u8 *copy_string(u8 *destination, const char *source) {
    u8 *destination_start;

    destination_start = destination;
    if (*source != 0) {
        do {
            *destination++ = *source++;
        } while (*source != 0);
    }
    *destination = 0;
    return destination_start;
}
