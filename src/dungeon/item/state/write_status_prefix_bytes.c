#include "common.h"
#include "dungeon/item/state.h"

/* Writes the bytes 0x12, 0x10, and 0, then returns the next output position. */
u8 *write_status_prefix_bytes(u8 *dst) {
    *dst = 0x12;
    dst = dst + 1;
    *dst = 0x10;
    dst = dst + 1;
    *dst = 0;
    return dst + 1;
}
